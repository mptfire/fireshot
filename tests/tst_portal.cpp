#include "screengrabber.h"

#include <QApplication>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QTest>

// The request path and token follow the portal spec: the Response signal
// subscription is matched against exactly these strings, so they must be
// right.
class TestPortalHelpers : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void requestPathFollowsThePortalSpec();
    void differentCallersAndTokensGiveDifferentPaths();
    void tokensStayWithinTheAllowedCharset();
};

void TestPortalHelpers::requestPathFollowsThePortalSpec()
{
    QCOMPARE(ScreenGrabber::portalRequestPath(QStringLiteral(":1.567"),
                                              QStringLiteral("fireshot00ff")),
             QStringLiteral("/org/freedesktop/portal/desktop/request/1_567/fireshot00ff"));
}

void TestPortalHelpers::differentCallersAndTokensGiveDifferentPaths()
{
    const QString ours = ScreenGrabber::portalRequestPath(QStringLiteral(":1.567"), QStringLiteral("tok1"));
    const QString otherCaller =
      ScreenGrabber::portalRequestPath(QStringLiteral(":1.568"), QStringLiteral("tok1"));
    const QString otherToken =
      ScreenGrabber::portalRequestPath(QStringLiteral(":1.567"), QStringLiteral("tok2"));

    QVERIFY(ours != otherCaller);
    QVERIFY(ours != otherToken);
}

void TestPortalHelpers::tokensStayWithinTheAllowedCharset()
{
    // The spec allows only [A-Za-z0-9_] in a handle token.
    static const QRegularExpression allowed(QStringLiteral("^[A-Za-z0-9_]+$"));
    QSet<QString> seen;
    for (int i = 0; i < 200; ++i) {
        const QString token = ScreenGrabber::portalHandleToken();
        QVERIFY2(allowed.match(token).hasMatch(), qPrintable(token));
        QVERIFY(token.size() <= 64);
        seen.insert(token);
    }
    QCOMPARE(seen.size(), 200);
}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    TestPortalHelpers tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "tst_portal.moc"
