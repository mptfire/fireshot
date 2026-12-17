#ifndef FIRESHOT_COUNTDOWNBADGE_H
#define FIRESHOT_COUNTDOWNBADGE_H

#include <QPointer>
#include <QWidget>

class CountdownController;
class QKeyEvent;
class QMouseEvent;
class QPaintEvent;
class QScreen;
class QShowEvent;

// Small always-on-top window that shows a countdown and can cancel it.
//
// It is a badge rather than a full-screen layer so the application being
// captured stays reachable: menus and tooltips can be opened during the delay
// while the badge itself still takes the cancel click.
class CountdownBadge : public QWidget
{
    Q_OBJECT
public:
    // The badge follows controller and closes itself when the countdown ends
    // or is cancelled. It does not own the controller.
    explicit CountdownBadge(CountdownController* controller);

    // Positions the badge at the bottom centre of screen. Compositors that
    // place windows themselves may ignore this.
    void placeOn(QScreen* screen);

    // Seconds shown right now: the remaining time rounded up.
    int displayedSeconds() const;

signals:
    // The user clicked the badge or pressed Escape. Cancelling is left to the
    // receiver.
    void cancelRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;

private Q_SLOTS:
    void onRemainingTimeChanged(int remainingMilliseconds);
    void closeAndDelete();

private:
    QPointer<CountdownController> m_controller;
    int m_remainingMs = 0;
};

#endif
