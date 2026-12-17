#include "countdownbadge.h"
#include "countdowncontroller.h"

#include <QPointer>
#include <QApplication>
#include <QSignalSpy>
#include <QTest>

#include <memory>

namespace {
// Timers fire a little late under load; a countdown must not finish early.
constexpr qint64 NotEarlierThanMs = 0;
constexpr qint64 FarTooLateMs = 1500;
}

class TestCountdownController : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void finishesAfterTheConfiguredTime();
    void reportsNonIncreasingRemainingTimeEndingAtZero();
    void startingWithZeroStillFinishes();
    void cancelEmitsCancelledAndNeverFinished();
    void cancelWhileIdleDoesNothing();
    void extendMakesTheCountdownLastLonger();
    void shortenMakesTheCountdownEndSooner();
    void shorteningPastTheEndFinishesAtTheNextTick();
    void totalFollowsExtend();
    void idleControllerReportsNothingRunning();
};

void TestCountdownController::finishesAfterTheConfiguredTime()
{
    CountdownController controller;
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);
    QElapsedTimer clock;
    clock.start();

    controller.start(300);

    QVERIFY(finishedSpy.wait(3000));
    const qint64 elapsed = clock.elapsed();
    QVERIFY2(elapsed >= 300 + NotEarlierThanMs, qPrintable(QString::fromLatin1("finished after %1 ms").arg(elapsed)));
    QVERIFY2(elapsed < 300 + FarTooLateMs, qPrintable(QString::fromLatin1("finished after %1 ms").arg(elapsed)));
    QVERIFY(!controller.isRunning());
    QCOMPARE(controller.remainingMilliseconds(), 0);
}

void TestCountdownController::reportsNonIncreasingRemainingTimeEndingAtZero()
{
    CountdownController controller;
    QSignalSpy remainingSpy(&controller, &CountdownController::remainingTimeChanged);
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);

    controller.start(250);

    QVERIFY(finishedSpy.wait(3000));
    QVERIFY(remainingSpy.count() >= 2);
    QVERIFY(remainingSpy.first().at(0).toInt() <= 250);
    int previous = 250;
    for (const QList<QVariant>& arguments : remainingSpy) {
        const int value = arguments.at(0).toInt();
        QVERIFY2(value <= previous, qPrintable(QString::fromLatin1("%1 after %2").arg(value).arg(previous)));
        QVERIFY(value >= 0);
        previous = value;
    }
    QCOMPARE(previous, 0);
}

void TestCountdownController::startingWithZeroStillFinishes()
{
    CountdownController controller;
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);

    controller.start(0);

    QVERIFY(finishedSpy.wait(3000));
    QVERIFY(!controller.isRunning());
}

void TestCountdownController::cancelEmitsCancelledAndNeverFinished()
{
    CountdownController controller;
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);
    QSignalSpy cancelledSpy(&controller, &CountdownController::cancelled);

    controller.start(10000);
    controller.cancel();

    QCOMPARE(cancelledSpy.count(), 1);
    QTest::qWait(150);
    QCOMPARE(finishedSpy.count(), 0);
    QVERIFY(!controller.isRunning());
    QCOMPARE(controller.remainingMilliseconds(), 0);
}

void TestCountdownController::cancelWhileIdleDoesNothing()
{
    CountdownController controller;
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);
    QSignalSpy cancelledSpy(&controller, &CountdownController::cancelled);

    controller.cancel();

    QCOMPARE(finishedSpy.count(), 0);
    QCOMPARE(cancelledSpy.count(), 0);
}

void TestCountdownController::extendMakesTheCountdownLastLonger()
{
    CountdownController controller;
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);
    QElapsedTimer clock;
    clock.start();

    controller.start(300);
    QTest::qWait(150);
    controller.extend(400);

    QVERIFY(finishedSpy.wait(5000));
    const qint64 elapsed = clock.elapsed();
    QVERIFY2(elapsed >= 690, qPrintable(QString::fromLatin1("finished after %1 ms").arg(elapsed)));
    QVERIFY(elapsed < 2000);
}

void TestCountdownController::shortenMakesTheCountdownEndSooner()
{
    CountdownController controller;
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);
    QElapsedTimer clock;
    clock.start();

    controller.start(10000);
    controller.extend(-9700);

    QVERIFY(finishedSpy.wait(3000));
    QVERIFY(clock.elapsed() < 1500);
}

void TestCountdownController::shorteningPastTheEndFinishesAtTheNextTick()
{
    CountdownController controller;
    QSignalSpy finishedSpy(&controller, &CountdownController::finished);

    controller.start(10000);
    controller.extend(-20000);

    QVERIFY(finishedSpy.wait(2000));
    QCOMPARE(controller.remainingMilliseconds(), 0);
}

void TestCountdownController::totalFollowsExtend()
{
    CountdownController controller;

    controller.start(1000);
    QCOMPARE(controller.totalMilliseconds(), 1000);

    controller.extend(500);
    QCOMPARE(controller.totalMilliseconds(), 1500);

    controller.extend(-600);
    // Moving the deadline 600 ms earlier leaves 900 ms of a 900 ms countdown.
    QCOMPARE(controller.totalMilliseconds(), 900);
    QVERIFY(controller.remainingMilliseconds() <= 900);

    controller.extend(-5000);
    // Neither length nor time left goes negative.
    QCOMPARE(controller.totalMilliseconds(), 0);

    controller.cancel();
}

void TestCountdownController::idleControllerReportsNothingRunning()
{
    CountdownController controller;

    QVERIFY(!controller.isRunning());
    QCOMPARE(controller.remainingMilliseconds(), 0);
}

class TestCountdownBadge : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void showsTheRemainingSecondsRoundedUp();
    void clickAndEscapeRequestCancellation();
    void plusAndMinusShiftTheDeadline();
    void closesItselfWhenTheCountdownEnds();
    void closesItselfWhenTheCountdownIsCancelled();
    void closesWhenControllerIsDestroyed();
};

void TestCountdownBadge::showsTheRemainingSecondsRoundedUp()
{
    CountdownController controller;
    std::unique_ptr<CountdownBadge> badge(new CountdownBadge(&controller));

    QCOMPARE(badge->displayedSeconds(), 0);
    controller.start(3200);
    QCOMPARE(badge->displayedSeconds(), 4);

    controller.extend(-2000);
    QCOMPARE(badge->displayedSeconds(), 2);

    controller.cancel();
}

void TestCountdownBadge::clickAndEscapeRequestCancellation()
{
    CountdownController controller;
    std::unique_ptr<CountdownBadge> badge(new CountdownBadge(&controller));
    QSignalSpy requestedSpy(badge.get(), &CountdownBadge::cancelRequested);
    badge->show();
    controller.start(5000);

    QTest::mouseClick(badge.get(), Qt::LeftButton);
    QCOMPARE(requestedSpy.count(), 1);

    QTest::keyClick(badge.get(), Qt::Key_Escape);
    QCOMPARE(requestedSpy.count(), 2);

    // The badge only reports; the receiver decides about cancelling.
    QVERIFY(controller.isRunning());
    controller.cancel();
}

void TestCountdownBadge::plusAndMinusShiftTheDeadline()
{
    CountdownController controller;
    std::unique_ptr<CountdownBadge> badge(new CountdownBadge(&controller));
    badge->show();
    controller.start(3000);
    const int before = controller.remainingMilliseconds();

    QTest::keyClick(badge.get(), Qt::Key_Plus);
    QVERIFY(controller.remainingMilliseconds() >= before + 4900);
    QCOMPARE(badge->displayedSeconds(), 8);

    QTest::keyClick(badge.get(), Qt::Key_Minus);
    QVERIFY(qAbs(controller.remainingMilliseconds() - before) < 200);

    controller.cancel();
}

void TestCountdownBadge::closesItselfWhenTheCountdownEnds()
{
    CountdownController controller;
    QPointer<CountdownBadge> badge = new CountdownBadge(&controller);
    badge->show();

    controller.start(80);

    QTRY_VERIFY(badge.isNull());
}

void TestCountdownBadge::closesItselfWhenTheCountdownIsCancelled()
{
    CountdownController controller;
    QPointer<CountdownBadge> badge = new CountdownBadge(&controller);
    badge->show();
    controller.start(8000);

    controller.cancel();

    QTRY_VERIFY(badge.isNull());
}

// One main for both test classes; QTEST_MAIN would define it twice.
void TestCountdownBadge::closesWhenControllerIsDestroyed()
{
    auto* controller = new CountdownController();
    QPointer<CountdownBadge> badge = new CountdownBadge(controller);
    badge->show();
    controller->start(5000);

    delete controller;

    QTRY_VERIFY(badge.isNull());
}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    int status = 0;
    {
        TestCountdownController tests;
        status |= QTest::qExec(&tests, argc, argv);
    }
    {
        TestCountdownBadge tests;
        status |= QTest::qExec(&tests, argc, argv);
    }
    return status;
}

#include "tst_countdown.moc"
