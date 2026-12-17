#include "screengrabber.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QRandomGenerator>
#include <QScreen>
#include <QTimer>
#include <QUrl>

namespace {
const QString PortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PortalScreenshotInterface =
  QStringLiteral("org.freedesktop.portal.Screenshot");
const QString PortalRequestInterface = QStringLiteral("org.freedesktop.portal.Request");
const QString PortalRequestBasePath = QStringLiteral("/org/freedesktop/portal/desktop/request");
// A portal that never answers must not hang the capture forever, and its
// half-made request must not linger behind.
constexpr int PortalTimeoutMs = 30 * 1000;
constexpr uint PortalResponseSuccess = 0;
constexpr uint PortalResponseCancelled = 1;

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

QString ScreenGrabber::portalRequestPath(const QString& baseService, const QString& token)
{
    // The spec builds the request path from the caller's unique bus name
    // (":1.567" becomes "1_567") and the handle token.
    QString sender = baseService;
    if (sender.startsWith(QLatin1Char(':'))) {
        sender.remove(0, 1);
    }
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    return PortalRequestBasePath + QLatin1Char('/') + sender + QLatin1Char('/') + token;
}

QString ScreenGrabber::portalHandleToken()
{
    // A token may contain only [A-Za-z0-9_]; 8 hex digits keep two of our own
    // requests from colliding.
    return QStringLiteral("fireshot%1")
      .arg(QRandomGenerator::system()->generate(), 8, 16, QLatin1Char('0'));
}

ScreenGrabber::ScreenGrabber(QObject* parent)
  : QObject(parent)
{
}

ScreenGrabber::~ScreenGrabber()
{
    // A grabber destroyed mid-request must not keep the subscription alive.
    stopPortalWatch();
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

    const QString token = portalHandleToken();
    // The spec predicts the request object path from our unique bus name and
    // the handle token. Subscribing to that exact path before the call closes
    // two traps: an answer that arrives before a late subscription would be
    // lost, and a wildcard match would also catch other applications' request
    // answers and mistake them for ours.
    m_requestPath = portalRequestPath(bus.baseService(), token);
    m_subscribedPath = m_requestPath;
    m_portalPending = true;
    const bool listening = bus.connect(PortalService,
                                       m_subscribedPath,
                                       PortalRequestInterface,
                                       QStringLiteral("Response"),
                                       this,
                                       SLOT(onPortalResponse(uint,QVariantMap)));
    if (!listening) {
        m_portalPending = false;
        emit failed(tr("Could not listen for the screenshot portal's answer."));
        return;
    }

    m_portalTimeout = new QTimer(this);
    m_portalTimeout->setSingleShot(true);
    connect(m_portalTimeout, &QTimer::timeout, this, &ScreenGrabber::onPortalTimeout);
    m_portalTimeout->start(PortalTimeoutMs);

    QDBusInterface portal(PortalService,
                          QStringLiteral("/org/freedesktop/portal/desktop"),
                          PortalScreenshotInterface,
                          bus);
    if (!portal.isValid()) {
        failPortal(tr("The screenshot portal is not available."));
        return;
    }

    QVariantMap options;
    options.insert(QStringLiteral("handle_token"), token);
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
        failPortal(tr("The screenshot portal refused the request: %1").arg(reply.error().message()));
        return;
    }
    // The reply names the request object; keep it as the Close() target on
    // timeout. With handle_token sent, the spec guarantees it equals the
    // predicted path we subscribed to. The answer itself arrives as the
    // Response signal on that path.
    const QDBusObjectPath handle = reply.value();
    if (!handle.path().isEmpty()) {
        m_requestPath = handle.path();
    }
}

void ScreenGrabber::onPortalResponse(uint response, const QVariantMap& results)
{
    if (!m_portalPending) {
        // Late signal after a timeout or a closed request.
        return;
    }
    stopPortalWatch();

    if (response != PortalResponseSuccess) {
        emit failed(response == PortalResponseCancelled
                      ? tr("The screenshot was cancelled in the portal dialog.")
                      : tr("The screenshot portal rejected the request (response %1).").arg(response));
        return;
    }

    const QUrl source(results.value(QStringLiteral("uri")).toString());
    const QString file = source.isLocalFile() ? source.toLocalFile() : QString();
    QImage image(file);
    if (image.isNull()) {
        emit failed(tr("The screenshot portal returned an image that could not be read."));
        return;
    }
    // The portal leaves the image for the caller to remove; remove it only now
    // that it was read successfully, so an unexpected URI cannot delete a file.
    if (!file.isEmpty()) {
        QFile::remove(file);
    }

    ScreenCapture capture;
    capture.geometry = desktopGeometry();
    capture.devicePixelRatio = scaleFor(image, capture.geometry);
    image.setDevicePixelRatio(capture.devicePixelRatio);
    capture.image = QPixmap::fromImage(image);
    emit finished(capture);
}

void ScreenGrabber::onPortalTimeout()
{
    if (!m_portalPending) {
        return;
    }
    const QString path = m_requestPath;
    stopPortalWatch();
    // Ask the portal to drop the half-made request, so nothing is left behind
    // on the bus. Fire and forget: if the portal is stuck, this call also gets
    // no answer.
    const QDBusMessage close =
      QDBusMessage::createMethodCall(PortalService, path, PortalRequestInterface, QStringLiteral("Close"));
    QDBusConnection::sessionBus().asyncCall(close);
    emit failed(tr("The screenshot portal did not answer within %1 s; its half-made request was asked to close.")
                  .arg(PortalTimeoutMs / 1000));
}

void ScreenGrabber::stopPortalWatch()
{
    if (m_portalTimeout) {
        m_portalTimeout->stop();
    }
    if (m_portalPending) {
        m_portalPending = false;
        QDBusConnection::sessionBus().disconnect(PortalService,
                                                 m_subscribedPath,
                                                 PortalRequestInterface,
                                                 QStringLiteral("Response"),
                                                 this,
                                                 SLOT(onPortalResponse(uint,QVariantMap)));
    }
}

void ScreenGrabber::failPortal(const QString& message)
{
    stopPortalWatch();
    emit failed(message);
}
