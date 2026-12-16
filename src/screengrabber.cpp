#include "screengrabber.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QScreen>
#include <QUrl>

namespace {
const QString PortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PortalScreenshotInterface =
  QStringLiteral("org.freedesktop.portal.Screenshot");
const QString PortalRequestInterface = QStringLiteral("org.freedesktop.portal.Request");
constexpr uint PortalResponseSuccess = 0;

QRect desktopGeometry()
{
    QRect result;
    const QList<QScreen*> screens = QGuiApplication::screens();
    for (QScreen* screen : screens) {
        result = result.united(screen->geometry());
    }
    return result;
}

// The portal hands out device pixels without saying at which scale. Derive the
// scale from the image width and snap to the common factors when it is close,
// so that whole logical coordinates map to whole pixels.
qreal scaleFor(const QImage& image, const QRect& geometry)
{
    if (geometry.width() <= 0) {
        return 1.0;
    }
    const qreal measured = qreal(image.width()) / qreal(geometry.width());
    for (const qreal candidate : { 1.0, 1.25, 1.5, 1.75, 2.0, 2.25, 2.5, 3.0, 4.0 }) {
        if (qAbs(measured - candidate) < 0.02) {
            return candidate;
        }
    }
    return measured;
}
} // namespace

bool ScreenGrabber::usesPortal()
{
    return QGuiApplication::platformName() != QLatin1String("xcb");
}

ScreenGrabber::ScreenGrabber(QObject* parent)
  : QObject(parent)
{
}

void ScreenGrabber::grabAll()
{
    if (usesPortal()) {
        grabWithPortal();
    } else {
        grabWithQt();
    }
}

void ScreenGrabber::grabWithQt()
{
    const QList<QScreen*> screens = QGuiApplication::screens();
    if (screens.isEmpty()) {
        emit failed(tr("No screens are available."));
        return;
    }

    QRect unionRect;
    qreal maxRatio = 1.0;
    for (QScreen* screen : screens) {
        unionRect = unionRect.united(screen->geometry());
        maxRatio = qMax(maxRatio, screen->devicePixelRatio());
    }

    const QSize canvasSize = (QSizeF(unionRect.size()) * maxRatio).toSize();
    QImage canvas(canvasSize, QImage::Format_ARGB32_Premultiplied);
    if (canvas.isNull()) {
        emit failed(tr("Could not reserve a %1 by %2 image for the capture.")
                      .arg(canvasSize.width())
                      .arg(canvasSize.height()));
        return;
    }
    canvas.setDevicePixelRatio(maxRatio);
    canvas.fill(Qt::black);

    QPainter painter(&canvas);
    for (QScreen* screen : screens) {
        // Window 0 is the screen's root window, and x and y are relative to it.
        const QRect logical = screen->geometry();
        const QPixmap grabbed =
          screen->grabWindow(0, logical.x(), logical.y(), logical.width(), logical.height());
        if (grabbed.isNull()) {
            painter.end();
            emit failed(tr("Grabbing the screen %1 failed.").arg(screen->name()));
            return;
        }
        QImage part = grabbed.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        // Draw the grabbed pixels into the screen's logical area whatever
        // their own scale is.
        part.setDevicePixelRatio(1.0);
        painter.drawImage(logical.translated(-unionRect.topLeft()),
                          part,
                          QRect(QPoint(0, 0), part.size()));
    }
    painter.end();

    ScreenCapture capture;
    capture.image = QPixmap::fromImage(canvas);
    capture.geometry = unionRect;
    capture.devicePixelRatio = maxRatio;
    emit finished(capture);
}

void ScreenGrabber::grabWithPortal()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        emit failed(tr("The session bus is not available, which the screenshot portal needs."));
        return;
    }

    // Listen before asking. The portal may answer as soon as the call returns,
    // and a signal nobody is listening for is dropped.
    m_listeningToPortal = bus.connect(PortalService,
                                      QString(),
                                      PortalRequestInterface,
                                      QStringLiteral("Response"),
                                      this,
                                      SLOT(onPortalResponse(uint,QVariantMap)));
    if (!m_listeningToPortal) {
        emit failed(tr("Could not listen for the screenshot portal's answer."));
        return;
    }

    QDBusInterface portal(PortalService,
                          QStringLiteral("/org/freedesktop/portal/desktop"),
                          PortalScreenshotInterface,
                          bus);
    if (!portal.isValid()) {
        stopListeningToPortal();
        emit failed(tr("The screenshot portal is not available."));
        return;
    }

    QVariantMap options;
    options.insert(QStringLiteral("interactive"), false);
    options.insert(QStringLiteral("modal"), false);

    QDBusPendingCallWatcher* watcher =
      new QDBusPendingCallWatcher(portal.asyncCall(QStringLiteral("Screenshot"), QString(), options),
                                   this);
    connect(watcher,
            &QDBusPendingCallWatcher::finished,
            this,
            &ScreenGrabber::onScreenshotCallFinished);
}

void ScreenGrabber::onScreenshotCallFinished(QDBusPendingCallWatcher* watcher)
{
    watcher->deleteLater();
    const QDBusPendingReply<QDBusObjectPath> reply = *watcher;
    if (reply.isError()) {
        stopListeningToPortal();
        emit failed(tr("The screenshot portal refused the request: %1").arg(reply.error().message()));
    }
    // The answer arrives as the Response signal.
}

void ScreenGrabber::onPortalResponse(uint response, const QVariantMap& results)
{
    stopListeningToPortal();

    if (response != PortalResponseSuccess) {
        emit failed(response == 1 ? tr("The screenshot was cancelled in the portal dialog.")
                                  : tr("The screenshot portal rejected the request (response %1).")
                                      .arg(response));
        return;
    }

    const QString file = QUrl(results.value(QStringLiteral("uri")).toString()).toLocalFile();
    QImage image(file);
    // The portal leaves the image for the caller to remove.
    QFile::remove(file);

    if (image.isNull()) {
        emit failed(tr("The screenshot portal returned an image that could not be read."));
        return;
    }

    ScreenCapture capture;
    capture.geometry = desktopGeometry();
    capture.devicePixelRatio = scaleFor(image, capture.geometry);
    image.setDevicePixelRatio(capture.devicePixelRatio);
    capture.image = QPixmap::fromImage(image);
    emit finished(capture);
}

void ScreenGrabber::stopListeningToPortal()
{
    if (!m_listeningToPortal) {
        return;
    }
    m_listeningToPortal = false;
    QDBusConnection::sessionBus().disconnect(PortalService,
                                             QString(),
                                             PortalRequestInterface,
                                             QStringLiteral("Response"),
                                             this,
                                             SLOT(onPortalResponse(uint,QVariantMap)));
}
