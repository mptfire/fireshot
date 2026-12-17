#include "screengrabber.h"

#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTemporaryFile>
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
    void portalTempFileCheckRejectsSymlink();
    void portalTempFileCheckRejectsStaleFile();
    void portalTempFileCheckAcceptsFreshTempFile();
    void portalTempFileCheckRejectsInvalidTime();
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


void TestPortalHelpers::portalTempFileCheckRejectsSymlink()
{
    QTemporaryDir dir;
    const QString target = dir.filePath(QStringLiteral("target.png"));
    QFile file(target);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("x");
    file.close();
    const QString link = dir.filePath(QStringLiteral("link.png"));
    QVERIFY(QFile::link(target, link));
    QVERIFY(QFileInfo(link).isSymLink());

    const QDateTime now = QDateTime::currentDateTimeUtc();
    QVERIFY(!ScreenGrabber::isSafePortalTempFile(link, now));
}

void TestPortalHelpers::portalTempFileCheckRejectsStaleFile()
{
    QTemporaryFile file(QDir::tempPath() + QStringLiteral("/fireshot-portal-old-XXXXXX.png"));
    QVERIFY(file.open());
    file.write("x");
    file.flush();
    const QString path = file.fileName();
    // Age the file well past the request window.
    QVERIFY(file.setFileTime(QDateTime::currentDateTime().addSecs(-3600),
                             QFileDevice::FileModificationTime));
    file.close();

    const QDateTime now = QDateTime::currentDateTimeUtc();
    QVERIFY(!ScreenGrabber::isSafePortalTempFile(path, now));
    file.remove();
}

void TestPortalHelpers::portalTempFileCheckAcceptsFreshTempFile()
{
    QTemporaryFile file(QDir::tempPath() + QStringLiteral("/fireshot-portal-new-XXXXXX.png"));
    QVERIFY(file.open());
    file.write("x");
    file.flush();
    const QString path = file.fileName();

    const QDateTime now = QDateTime::currentDateTimeUtc();
    QVERIFY(ScreenGrabber::isSafePortalTempFile(path, now));
    file.close();
    file.remove();
}

void TestPortalHelpers::portalTempFileCheckRejectsInvalidTime()
{
    QTemporaryFile file(QDir::tempPath() + QStringLiteral("/fireshot-portal-inv-XXXXXX.png"));
    QVERIFY(file.open());
    file.write("x");
    file.flush();
    const QString path = file.fileName();

    QVERIFY(!ScreenGrabber::isSafePortalTempFile(path, QDateTime())); // invalid timestamp
    file.close();
    file.remove();
}

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    TestPortalHelpers tests;
    return QTest::qExec(&tests, argc, argv);
}

#include "tst_portal.moc"
