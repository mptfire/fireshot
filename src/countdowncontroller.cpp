#include "countdowncontroller.h"

#include <QTimer>

#include <climits>

namespace {
constexpr int TickIntervalMs = 50;
}

CountdownController::CountdownController(QObject* parent)
  : QObject(parent)
  , m_timer(new QTimer(this))
{
    m_timer->setTimerType(Qt::PreciseTimer);
    connect(m_timer, &QTimer::timeout, this, &CountdownController::onTick);
}

void CountdownController::start(int milliseconds)
{
    m_totalMs = qMax(0, milliseconds);
    m_clock.start();
    m_deadlineMs = m_clock.elapsed() + m_totalMs;
    m_running = true;
    emit remainingTimeChanged(remainingMilliseconds());
    m_timer->start(TickIntervalMs);
}

void CountdownController::cancel()
{
    if (!m_running) {
        return;
    }
    m_running = false;
    m_timer->stop();
    emit cancelled();
}

void CountdownController::extend(int milliseconds)
{
    if (!m_running) {
        return;
    }
    const qint64 now = m_clock.elapsed();
    m_deadlineMs = qMax(m_deadlineMs + qint64(milliseconds), now);
    // Keep the length at least as long as the time left, so the fraction
    // "time left / length" stays within 0..1 for whoever draws a progress ring.
    const qint64 nextTotal = qMax<qint64>(0, qint64(m_totalMs) + qint64(milliseconds));
    m_totalMs = int(qBound<qint64>(qint64(remainingMilliseconds()), nextTotal, qint64(INT_MAX)));
    emit remainingTimeChanged(remainingMilliseconds());
}

bool CountdownController::isRunning() const
{
    return m_running;
}

int CountdownController::remainingMilliseconds() const
{
    if (!m_running) {
        return 0;
    }
    return int(qMax<qint64>(0, m_deadlineMs - m_clock.elapsed()));
}

int CountdownController::totalMilliseconds() const
{
    return m_totalMs;
}

void CountdownController::onTick()
{
    if (!m_running) {
        return;
    }
    const int remaining = remainingMilliseconds();
    emit remainingTimeChanged(remaining);
    if (remaining <= 0) {
        m_running = false;
        m_timer->stop();
        emit finished();
    }
}
