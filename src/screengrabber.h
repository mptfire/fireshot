#ifndef FIRESHOT_SCREENGRABBER_H
#define FIRESHOT_SCREENGRABBER_H

#include "capturegeometry.h"

#include <QDateTime>
#include <QObject>
#include <QString>

class QTimer;
class QDBusPendingCallWatcher;

// Captures the whole desktop. On Wayland this goes through the
// xdg-desktop-portal Screenshot interface; elsewhere Qt grabs the screens.
class ScreenGrabber : public QObject
{
    Q_OBJECT
public:
    static constexpr int DefaultPortalTimeoutMs = 3 * 60 * 1000;

    static bool usesPortal();
    static QString portalRequestPath(const QString& baseService, const QString& token);
    static QString portalHandleToken();

    explicit ScreenGrabber(QObject* parent = nullptr,
                           int portalTimeoutMs = DefaultPortalTimeoutMs);
    ~ScreenGrabber() override;

    void grabAll();

signals:
    void finished(const ScreenCapture& capture);
    void failed(const QString& message);

private Q_SLOTS:
    void onScreenshotCallFinished(QDBusPendingCallWatcher* watcher);
    void onPortalResponse(uint response, const QVariantMap& results);
    void onPortalTimeout();

private:
    void grabWithQt();
    void grabWithPortal();
    void stopPortalWatch();
    void closePortalRequest(const QString& path);
    void failPortal(const QString& message);
    bool isSafePortalTempFile(const QString& filePath) const;

    int m_portalTimeoutMs = DefaultPortalTimeoutMs;
    QTimer* m_portalTimeout = nullptr;
    QDateTime m_requestStartedUtc;
    QString m_requestPath;
    QString m_subscribedPath;
    bool m_portalPending = false;
};

#endif
