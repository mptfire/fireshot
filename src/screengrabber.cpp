#include "screengrabber.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QRandomGenerator>
#include <QScreen>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <sys/stat.h>
#include <unistd.h>

namespace {
const QString PortalService = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PortalScreenshotInterface = QStringLiteral("org.freedesktop.portal.Screenshot");
const QString PortalRequestInterface = QStringLiteral("org.freedesktop.portal.Request");
const QString PortalRequestBasePath = QStringLiteral("/org/freedesktop/portal/desktop/request");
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

qreal scaleFor(const QImage& image, const QRect& geometry)
{
    if (geometry.width() <= 0 || image.width() <= 0) {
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

bool isInsideDirectory(const QString& canonicalFile, const QString& dirPath)
{
    if (dirPath.isEmpty()) {
        return false;
    }
    const QString canonicalDir = QFileInfo(dirPath).canonicalFilePath();
    if (canonicalDir.isEmpty()) {
        return false;
    }
    const QString prefix = canonicalDir.endsWith(QLatin1Char('/'))
                             ? canonicalDir
                             : (canonicalDir + QLatin1Char('/'));
    return canonicalFile.startsWith(prefix);
}
} // namespace

bool ScreenGrabber::usesPortal()
{
    const QString platform = QGuiApplication::platformName();
    return platform.startsWith(QLatin1String("wayland"));
}

QString ScreenGrabber::portalRequestPath(const QString& baseService, const QString& token)
{
    QString sender = baseService;
    if (sender.startsWith(QLatin1Char(':'))) {
        sender.remove(0, 1);
    }
    sender.replace(QLatin1Char('.'), QLatin1Char('_'));
    return PortalRequestBasePath + QLatin1Char('/') + sender + QLatin1Char('/') + token;
}

QString ScreenGrabber::portalHandleToken()
{
    // 64 bits of CSPRNG hex ([A-Za-z0-9_], total length 24 <= 64).
    const quint64 value = QRandomGenerator::system()->generate64();
    return QStringLiteral("fireshot%1").arg(value, 16, 16, QLatin1Char('0'));
}

ScreenGrabber::ScreenGrabber(QObject* parent, int portalTimeoutMs)
  : QObject(parent)
  , m_portalTimeoutMs(qMax(1000, portalTimeoutMs))
{
}

ScreenGrabber::~ScreenGrabber()
{
    const QString pendingPath = m_portalPending ? m_requestPath : QString();
    stopPortalWatch();
    if (!pendingPath.isEmpty()) {
        closePortalRequest(pendingPath);
    }
}

void ScreenGrabber::grabAll()
{
    if (m_portalPending) {
        return;
    }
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
        const QRect logical = screen->geometry();
        const QPixmap grabbed =
          screen->grabWindow(0, logical.x(), logical.y(), logical.width(), logical.height());
        if (grabbed.isNull()) {
            painter.end();
            emit failed(tr("Grabbing the screen %1 failed.").arg(screen->name()));
            return;
        }
        QImage part = grabbed.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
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
    m_requestStartedUtc = QDateTime::currentDateTimeUtc();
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

    if (!m_portalTimeout) {
        m_portalTimeout = new QTimer(this);
        m_portalTimeout->setSingleShot(true);
        connect(m_portalTimeout, &QTimer::timeout, this, &ScreenGrabber::onPortalTimeout);
    }
    m_portalTimeout->start(m_portalTimeoutMs);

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

    auto* watcher =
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
    if (!m_portalPending) {
        return;
    }

    const QDBusPendingReply<QDBusObjectPath> reply = *watcher;
    if (reply.isError()) {
        failPortal(tr("The screenshot portal refused the request: %1").arg(reply.error().message()));
        return;
    }

    const QString returnedPath = reply.value().path();
    if (returnedPath.isEmpty()) {
        return;
    }
    if (!returnedPath.startsWith(PortalRequestBasePath + QLatin1Char('/'))) {
        failPortal(tr("The screenshot portal returned an unexpected request handle."));
        return;
    }

    m_requestPath = returnedPath;
    if (returnedPath != m_subscribedPath) {
        QDBusConnection bus = QDBusConnection::sessionBus();
        bus.disconnect(PortalService,
                       m_subscribedPath,
                       PortalRequestInterface,
                       QStringLiteral("Response"),
                       this,
                       SLOT(onPortalResponse(uint,QVariantMap)));
        m_subscribedPath = returnedPath;
        if (!bus.connect(PortalService,
                         m_subscribedPath,
                         PortalRequestInterface,
                         QStringLiteral("Response"),
                         this,
                         SLOT(onPortalResponse(uint,QVariantMap)))) {
            failPortal(tr("Could not subscribe to the screenshot portal's request handle."));
        }
    }
}

bool ScreenGrabber::isSafePortalTempFile(const QString& filePath,
                                          const QDateTime& requestStartedUtc)
{
    if (filePath.isEmpty() || !requestStartedUtc.isValid()) {
        return false;
    }
    const QByteArray native = QFile::encodeName(filePath);
    struct stat st{};
    // Reject symlinks, non-regular files, and files not owned by this user.
    if (::lstat(native.constData(), &st) != 0 || !S_ISREG(st.st_mode)
        || st.st_uid != ::geteuid()) {
        return false;
    }

    const QFileInfo info(filePath);
    const QString canonical = info.canonicalFilePath();
    if (canonical.isEmpty()) {
        return false;
    }

    // Never unlink read-only Document Portal FUSE exports.
    const QString runtimeDir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (!runtimeDir.isEmpty() && isInsideDirectory(canonical, runtimeDir + QStringLiteral("/doc"))) {
        return false;
    }

    // Must be newly created by this request (2 s tolerance for filesystem mtime granularity).
    const QDateTime mtime = info.lastModified().toUTC();
    if (!mtime.isValid() || mtime < requestStartedUtc.addSecs(-2)) {
        return false;
    }

    // Allowlisted temp/staging locations used by xdg-desktop-portal backends.
    if (isInsideDirectory(canonical, QDir::tempPath())
        || isInsideDirectory(canonical, runtimeDir)
        || isInsideDirectory(canonical,
                             QStandardPaths::writableLocation(QStandardPaths::CacheLocation))) {
        return true;
    }

    // GNOME's portal writes "Screenshot..." files under PicturesLocation.
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    if (isInsideDirectory(canonical, pictures)
        && info.fileName().startsWith(QLatin1String("Screenshot"))) {
        return true;
    }

    return false;
}

void ScreenGrabber::onPortalResponse(uint response, const QVariantMap& results)
{
    if (!m_portalPending) {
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
    if (!source.isLocalFile()
        || (!source.host().isEmpty() && source.host() != QLatin1String("localhost"))) {
        emit failed(tr("The screenshot portal returned a non-local URI."));
        return;
    }

    const QString file = source.toLocalFile();
    QImageReader reader(file);
    reader.setAutoTransform(true);
    QImage image = reader.read();
    if (image.isNull()) {
        emit failed(tr("The screenshot portal returned an image that could not be read."));
        return;
    }

    if (isSafePortalTempFile(file, m_requestStartedUtc)) {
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
    closePortalRequest(path);
    emit failed(tr("The screenshot portal did not answer within %1 s; its half-made request was asked to close.")
                  .arg(m_portalTimeoutMs / 1000));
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

void ScreenGrabber::closePortalRequest(const QString& path)
{
    if (!path.startsWith(PortalRequestBasePath + QLatin1Char('/'))) {
        return;
    }
    const QDBusMessage close = QDBusMessage::createMethodCall(PortalService,
                                                              path,
                                                              PortalRequestInterface,
                                                              QStringLiteral("Close"));
    QDBusConnection::sessionBus().asyncCall(close);
}

void ScreenGrabber::failPortal(const QString& message)
{
    stopPortalWatch();
    emit failed(message);
}
