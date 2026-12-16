#ifndef FIRESHOT_COUNTDOWNCONTROLLER_H
#define FIRESHOT_COUNTDOWNCONTROLLER_H

#include <QElapsedTimer>
#include <QObject>

class QTimer;

// One countdown measured against a monotonic deadline.
//
// The remaining time is read from the clock on every tick instead of dropping
// by one interval per tick, so late ticks do not add up: a 3000 ms countdown
// ends 3000 ms after start, not three ticks later.
class CountdownController : public QObject
{
    Q_OBJECT
public:
    explicit CountdownController(QObject* parent = nullptr);

    // Starts a countdown of the given length. finished() follows once the time
    // is up, also for a length of zero.
    void start(int milliseconds);

    // Stops a running countdown and emits cancelled(). Does nothing when idle.
    void cancel();

    // Moves the deadline by the given amount: positive adds time, negative
    // removes it. The deadline never moves into the past, so removing more
    // time than is left ends the countdown at the next tick.
    void extend(int milliseconds);

    bool isRunning() const;

    // Time left. Never negative; zero when idle.
    int remainingMilliseconds() const;

    // Length the remaining time is measured against. Changes with extend().
    int totalMilliseconds() const;

signals:
    // Raised about every 50 ms while running. The last value before finished()
    // is 0.
    void remainingTimeChanged(int remainingMilliseconds);
    void cancelled();
    void finished();

private:
    void onTick();

    QElapsedTimer m_clock;
    QTimer* m_timer;
    qint64 m_deadlineMs = 0;
    int m_totalMs = 0;
    bool m_running = false;
};

#endif
