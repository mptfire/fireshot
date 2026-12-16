#ifndef FIRESHOT_SCREENGRABBER_H
#define FIRESHOT_SCREENGRABBER_H

#include "capturegeometry.h"

#include <QObject>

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

    explicit ScreenGrabber(QObject* parent = nullptr);

    // Starts a capture of every screen. finished() or failed() follows.
    void grabAll();

signals:
    void finished(const ScreenCapture& capture);
    void failed(const QString& message);

private Q_SLOTS:
    void onScreenshotCallFinished(QDBusPendingCallWatcher* watcher);
    void onPortalResponse(uint response, const QVariantMap& results);

private:
    void grabWithQt();
    void grabWithPortal();
    void stopListeningToPortal();

    bool m_listeningToPortal = false;
};

#endif
