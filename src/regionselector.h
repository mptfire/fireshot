#ifndef FIRESHOT_REGIONSELECTOR_H
#define FIRESHOT_REGIONSELECTOR_H

#include "capturegeometry.h"

#include <QImage>
#include <QRect>
#include <QWidget>

#include <optional>

class CountdownController;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QShowEvent;

// Full-screen layer over one screen on which the user drags out a rectangle.
//
// It shows the already-captured image, not the live screen, so what is
// selected is exactly what was captured, on Wayland as on X11.
//
// Auto-capture: with a selection in place, the T key — or a drag release,
// when autocaptureMilliseconds is set — starts a countdown anchored on the
// region. When it ends, the selector hides and emits autocaptureRequested,
// so the session can re-capture the screen and crop the same region from the
// fresh grab: this is how an open menu or tooltip gets into the shot.
class RegionSelector : public QWidget
{
    Q_OBJECT
public:
    // What to do with the region once it is chosen.
    enum class Action { Copy, Save };
    Q_ENUM(Action)

    // capture: the desktop capture to show.
    // screenGeometry: the screen this selector covers, in logical desktop
    // coordinates.
    // autoAcceptAction: when set, releasing the mouse after a drag accepts the
    // region at once instead of waiting for a key (unless autocapture is on).
    // autocaptureMilliseconds: when above zero, a drag release starts the
    // countdown for the automatic re-capture; the T key always works, with
    // this duration or a default.
    RegionSelector(const ScreenCapture& capture,
                   const QRect& screenGeometry,
                   std::optional<Action> autoAcceptAction = std::nullopt,
                   int autocaptureMilliseconds = 0);

    // Shows the selector covering its screen.
    void showFullScreenOnScreen();

    // The dragged rectangle in this widget's coordinates. Empty before a drag.
    QRect selection() const;

    // True while the region countdown is running.
    bool isCountingDown() const;

signals:
    // The logical rectangle, in desktop coordinates.
    void regionChosen(const QRect& desktopRegion, RegionSelector::Action action);
    // The countdown ended: re-capture the screen and crop this region.
    void autocaptureRequested(const QRect& desktopRegion, RegionSelector::Action action);
    void cancelled();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;

private Q_SLOTS:
    void onAutocaptureFinished();

private:
    void accept(Action action);
    void startCountdown(int milliseconds);
    void stopCountdown();
    void moveSelection(int dx, int dy);
    void resizeSelection(int dx, int dy);
    void updateDrag(const QPoint& position);
    QRectF imageSourceFor(const QRect& desktopRect) const;
    QRect toDesktop(const QRect& localRect) const;

    const QImage m_image;
    const QRect m_screenGeometry;
    const QRect m_captureGeometry;
    const qreal m_devicePixelRatio;
    const std::optional<Action> m_autoAcceptAction;
    const int m_autocaptureMs;
    CountdownController* m_countdown = nullptr;
    bool m_countingDown = false;
    QRect m_selection;
    QPoint m_dragOrigin;
    bool m_dragging = false;
};

#endif
