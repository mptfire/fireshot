#ifndef FIRESHOT_SCREENGRABBER_H
#define FIRESHOT_SCREENGRABBER_H

#include "capturegeometry.h"

#include <QObject>
#include <QString>

class QTimer;
class QDBusPendingCallWatcher;

// Captures the whole desktop. On Wayland this has to go through the
// xdg-desktop-portal Screenshot interface, because the compositor does not
// let a regular client read the screen. Elsewhere Qt grabs the screens.
class ScreenGrabber : public QObject
{
    Q_OBJECT
public:
    // True when captures need the portal, which is the case on Wayland.
    static bool usesPortal();

    // The request object path the portal spec predicts for a caller's unique
    // bus name and a handle token: dots become underscores, the leading colon
    // of the name is dropped. ":1.567" plus "tok" becomes
    // /org/freedesktop/portal/desktop/request/1_567/tok
    static QString portalRequestPath(const QString& baseService, const QString& token);

    // A handle token for the request path: "fireshot" plus 8 hex digits.
    static QString portalHandleToken();

    explicit ScreenGrabber(QObject* parent = nullptr);
    ~ScreenGrabber() override;

    // Starts a capture of every screen. finished() or failed() follows.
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
    // Drops the match and the timeout timer. Called on every end of a portal
    // request, successful or not.
    void stopPortalWatch();
    // Cleans up and reports a failed portal request.
    void failPortal(const QString& message);

    QTimer* m_portalTimeout = nullptr;
    QString m_requestPath;
    // The path the Response signal was subscribed on. The Close target
    // (m_requestPath) can be updated from the method reply, but the
    // subscription must always be torn down on the exact path it was set up
    // on, or the DBus match rule leaks.
    QString m_subscribedPath;
    bool m_portalPending = false;
};

#endif
