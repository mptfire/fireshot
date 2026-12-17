#include "capturegeometry.h"
#include "capturewindow.h"
#include "output.h"
#include "previewwindow.h"
#include "regionselector.h"

#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QColor>
#include <QComboBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSignalSpy>
#include <QToolButton>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTest>

namespace {

// A capture of the given logical area, filled with one colour.
ScreenCapture solidCapture(const QRect& geometry, qreal ratio, const QColor& colour)
{
    ScreenCapture capture;
    const QSize pixels = (QSizeF(geometry.size()) * ratio).toSize();
    QImage image(pixels, QImage::Format_ARGB32_Premultiplied);
    image.fill(colour);
    capture.image = QPixmap::fromImage(image);
    capture.geometry = geometry;
    capture.devicePixelRatio = ratio;
    return capture;
}

void drag(RegionSelector* selector, const QPoint& from, const QPoint& to)
{
    QTest::mousePress(selector, Qt::LeftButton, Qt::NoModifier, from);
    QTest::mouseMove(selector, to);
    QTest::mouseRelease(selector, Qt::LeftButton, Qt::NoModifier, to);
}

} // namespace

class TestCaptureGeometry : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void cropReturnsTheRequestedPixelsAtTheCaptureScale();
    void cropIsClippedToTheImage();
    void cropOutsideTheCaptureIsEmpty();
};

void TestCaptureGeometry::cropReturnsTheRequestedPixelsAtTheCaptureScale()
{
    // 8 by 6 pixels; the colour of a pixel encodes its coordinates.
    QImage image(8, 6, QImage::Format_RGB32);
    for (int y = 0; y < 6; ++y) {
        for (int x = 0; x < 8; ++x) {
            image.setPixel(x, y, qRgb(x * 30, y * 40, 0));
        }
    }
    ScreenCapture capture;
    capture.image = QPixmap::fromImage(image);
    capture.geometry = QRect(100, 50, 4, 3);
    capture.devicePixelRatio = 2.0;

    // Logical (101, 51) is one logical pixel in from the top left, which is
    // image pixel (2, 2) at scale 2.
    const QImage part = crop(capture, QRect(101, 51, 2, 1));

    QCOMPARE(part.size(), QSize(4, 2));
    QCOMPARE(part.pixelColor(0, 0), QColor(60, 80, 0));
    QCOMPARE(part.pixelColor(3, 1), QColor(150, 120, 0));
    QCOMPARE(part.devicePixelRatio(), 1.0);
}

void TestCaptureGeometry::cropIsClippedToTheImage()
{
    const ScreenCapture capture = solidCapture(QRect(0, 0, 8, 6), 1.0, Qt::black);

    const QImage part = crop(capture, QRect(5, 4, 10, 10));

    QCOMPARE(part.size(), QSize(3, 2));
}

void TestCaptureGeometry::cropOutsideTheCaptureIsEmpty()
{
    const ScreenCapture capture = solidCapture(QRect(0, 0, 8, 6), 1.0, Qt::black);

    QVERIFY(crop(capture, QRect(20, 20, 4, 4)).isNull());
}

class TestRegionSelector : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();

    void dragThenReturnChoosesTheRegionInDesktopCoordinates();
    void controlSChoosesSaving();
    void clickWithoutDragCancels();
    void escapeCancels();
    void autoAcceptChoosesOnRelease();
    void doubleClickAfterAutoAcceptDoesNotEmitTwice();
    void arrowKeysMoveAndResizeTheSelection();
    void pressTStartsCountdownThenRequestsAutocapture();
    void escapeDuringCountdownAbortsEverything();
    void clickDuringCountdownReturnsToSelection();
    void releaseStartsCountdownWhenAutocaptureEnabled();
    void plusThenMinusEndsTheCountdownEarly();
};

void TestRegionSelector::initTestCase()
{
    qRegisterMetaType<RegionSelector::Action>();
}

void TestRegionSelector::dragThenReturnChoosesTheRegionInDesktopCoordinates()
{
    const QRect screenGeometry(1000, 200, 400, 300);
    const ScreenCapture capture = solidCapture(QRect(0, 0, 1400, 500), 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    selector.showFullScreenOnScreen();
    QVERIFY(selector.isVisible());

    drag(&selector, QPoint(10, 20), QPoint(110, 220));

    QCOMPARE(selector.selection(), QRect(10, 20, 101, 201));
    QCOMPARE(chosenSpy.count(), 0);

    QTest::keyClick(&selector, Qt::Key_Return);

    QCOMPARE(chosenSpy.count(), 1);
    QCOMPARE(chosenSpy.first().at(0).toRect(), QRect(1010, 220, 101, 201));
    QCOMPARE(chosenSpy.first().at(1).value<RegionSelector::Action>(), RegionSelector::Action::Copy);
}

void TestRegionSelector::controlSChoosesSaving()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QTest::keyClick(&selector, Qt::Key_S, Qt::ControlModifier);

    QCOMPARE(chosenSpy.count(), 1);
    QCOMPARE(chosenSpy.first().at(1).value<RegionSelector::Action>(), RegionSelector::Action::Save);
}

void TestRegionSelector::clickWithoutDragCancels()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    QSignalSpy cancelledSpy(&selector, &RegionSelector::cancelled);
    selector.showFullScreenOnScreen();

    QTest::mousePress(&selector, Qt::LeftButton, Qt::NoModifier, QPoint(10, 10));
    QTest::mouseRelease(&selector, Qt::LeftButton, Qt::NoModifier, QPoint(10, 10));

    QCOMPARE(cancelledSpy.count(), 1);
    QCOMPARE(chosenSpy.count(), 0);
    QVERIFY(selector.selection().isEmpty());
}

void TestRegionSelector::escapeCancels()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    QSignalSpy cancelledSpy(&selector, &RegionSelector::cancelled);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QTest::keyClick(&selector, Qt::Key_Escape);

    QCOMPARE(cancelledSpy.count(), 1);
    QCOMPARE(chosenSpy.count(), 0);
}

void TestRegionSelector::autoAcceptChoosesOnRelease()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, RegionSelector::Action::Save);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));

    QCOMPARE(chosenSpy.count(), 1);
    QCOMPARE(chosenSpy.first().at(0).toRect(), QRect(5, 5, 46, 46));
    QCOMPARE(chosenSpy.first().at(1).value<RegionSelector::Action>(), RegionSelector::Action::Save);
}

void TestRegionSelector::doubleClickAfterAutoAcceptDoesNotEmitTwice()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, RegionSelector::Action::Copy);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QCOMPARE(chosenSpy.count(), 1);

    // The release already accepted; a double-click afterwards must not emit
    // a second regionChosen.
    QTest::mouseDClick(&selector, Qt::LeftButton, Qt::NoModifier, QPoint(30, 30));
    QCOMPARE(chosenSpy.count(), 1);
}

void TestRegionSelector::arrowKeysMoveAndResizeTheSelection()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt);
    selector.showFullScreenOnScreen();
    drag(&selector, QPoint(10, 20), QPoint(110, 220));

    QTest::keyClick(&selector, Qt::Key_Right);
    QCOMPARE(selector.selection(), QRect(11, 20, 101, 201));

    QTest::keyClick(&selector, Qt::Key_Right, Qt::ShiftModifier);
    QCOMPARE(selector.selection(), QRect(11, 20, 102, 201));

    QTest::keyClick(&selector, Qt::Key_Down, Qt::ControlModifier);
    QCOMPARE(selector.selection(), QRect(11, 30, 102, 201));
}

void TestRegionSelector::pressTStartsCountdownThenRequestsAutocapture()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt, 120);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    QSignalSpy autoSpy(&selector, &RegionSelector::autocaptureRequested);
    QSignalSpy cancelledSpy(&selector, &RegionSelector::cancelled);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QTest::keyClick(&selector, Qt::Key_T);
    QVERIFY(selector.isCountingDown());

    // Not accepted straight away: the countdown runs first.
    QCOMPARE(chosenSpy.count(), 0);
    QCOMPARE(autoSpy.count(), 0);

    QTRY_COMPARE_WITH_TIMEOUT(autoSpy.count(), 1, 2000);
    QCOMPARE(chosenSpy.count(), 0);
    QCOMPARE(cancelledSpy.count(), 0);
    QVERIFY(!selector.isVisible());
    QCOMPARE(autoSpy.first().at(0).toRect(), QRect(5, 5, 46, 46));
    QCOMPARE(autoSpy.first().at(1).value<RegionSelector::Action>(), RegionSelector::Action::Copy);
}

void TestRegionSelector::escapeDuringCountdownAbortsEverything()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt, 400);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    QSignalSpy autoSpy(&selector, &RegionSelector::autocaptureRequested);
    QSignalSpy cancelledSpy(&selector, &RegionSelector::cancelled);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QTest::keyClick(&selector, Qt::Key_T);
    QVERIFY(selector.isCountingDown());

    QTest::keyClick(&selector, Qt::Key_Escape);
    QVERIFY(!selector.isCountingDown());
    QCOMPARE(cancelledSpy.count(), 1);

    // Longer than the countdown would have run: it must not fire any more.
    QTest::qWait(600);
    QCOMPARE(autoSpy.count(), 0);
    QCOMPARE(chosenSpy.count(), 0);
}

void TestRegionSelector::clickDuringCountdownReturnsToSelection()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    QSignalSpy autoSpy(&selector, &RegionSelector::autocaptureRequested);
    QSignalSpy cancelledSpy(&selector, &RegionSelector::cancelled);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QTest::keyClick(&selector, Qt::Key_T);
    QVERIFY(selector.isCountingDown());

    // A click while waiting means: redo the selection.
    QTest::mousePress(&selector, Qt::LeftButton, Qt::NoModifier, QPoint(20, 20));
    QVERIFY(!selector.isCountingDown());
    QTest::mouseMove(&selector, QPoint(60, 60));
    QTest::mouseRelease(&selector, Qt::LeftButton, Qt::NoModifier, QPoint(60, 60));
    QVERIFY(!selector.isCountingDown());

    QTest::qWait(150);
    QCOMPARE(autoSpy.count(), 0);
    QCOMPARE(cancelledSpy.count(), 0);
    QCOMPARE(chosenSpy.count(), 0);

    QTest::keyClick(&selector, Qt::Key_Return);
    QCOMPARE(chosenSpy.count(), 1);
    QCOMPARE(chosenSpy.first().at(0).toRect(), QRect(20, 20, 41, 41));
}

void TestRegionSelector::releaseStartsCountdownWhenAutocaptureEnabled()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt, 150);
    QSignalSpy chosenSpy(&selector, &RegionSelector::regionChosen);
    QSignalSpy autoSpy(&selector, &RegionSelector::autocaptureRequested);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QVERIFY(selector.isCountingDown());
    QCOMPARE(chosenSpy.count(), 0);

    QTRY_COMPARE_WITH_TIMEOUT(autoSpy.count(), 1, 2000);
    QCOMPARE(autoSpy.first().at(1).value<RegionSelector::Action>(), RegionSelector::Action::Copy);
}

void TestRegionSelector::plusThenMinusEndsTheCountdownEarly()
{
    const QRect screenGeometry(0, 0, 400, 300);
    const ScreenCapture capture = solidCapture(screenGeometry, 1.0, Qt::black);
    RegionSelector selector(capture, screenGeometry, std::nullopt, 8000);
    QSignalSpy autoSpy(&selector, &RegionSelector::autocaptureRequested);
    selector.showFullScreenOnScreen();

    drag(&selector, QPoint(5, 5), QPoint(50, 50));
    QTest::keyClick(&selector, Qt::Key_T);
    QVERIFY(selector.isCountingDown());

    QTest::keyClick(&selector, Qt::Key_Plus);
    QVERIFY(selector.isCountingDown());
    // 8 s + 5 s - 3 x 5 s pushes the deadline past "now", which the controller
    // clamps, so the countdown ends at the next tick. If neither key had an
    // effect, the countdown would outlive this check.
    QTest::keyClick(&selector, Qt::Key_Minus);
    QTest::keyClick(&selector, Qt::Key_Minus);
    QTest::keyClick(&selector, Qt::Key_Minus);

    QTRY_COMPARE_WITH_TIMEOUT(autoSpy.count(), 1, 2000);
}

// Writing a file, resolving the target name, and the clipboard call.
class TestOutput : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void directoryGetsAnAutomaticPngName();
    void takenFileNameIsNumbered();
    void missingDirectoryIsAnError();
    void writtenFileIsAPngOfTheSameSize();
    void copyPutsTheImageOnTheClipboard();
    void writeUniquePngCreatesPrivateFileAndNumbers();
    void writeUniquePngDoesNotFollowSymlink();
    void sanitizeForExportStripsText();
    void sanitizeHandlesIndexedAndMono();
};

void TestOutput::directoryGetsAnAutomaticPngName()
{
    QTemporaryDir dir;
    QString error;

    const QString target = Output::targetFilePath(dir.path(), &error);

    QVERIFY2(error.isEmpty(), qPrintable(error));
    QVERIFY(target.startsWith(dir.path() + QLatin1Char('/')));
    QVERIFY(target.contains(QLatin1String("fireshot_")));
    QVERIFY(target.endsWith(QLatin1String(".png")));
    QVERIFY(!QFileInfo::exists(target));
}

void TestOutput::takenFileNameIsNumbered()
{
    QTemporaryDir dir;
    QFile taken(dir.filePath(QStringLiteral("shot.png")));
    QVERIFY(taken.open(QIODevice::WriteOnly));
    taken.write("x");
    taken.close();
    QString error;

    // Nothing existing is overwritten; an extension is added when missing.
    QCOMPARE(Output::targetFilePath(dir.filePath(QStringLiteral("shot.png")), &error),
             dir.filePath(QStringLiteral("shot-1.png")));
    QCOMPARE(Output::targetFilePath(dir.filePath(QStringLiteral("shot")), &error),
             dir.filePath(QStringLiteral("shot-1.png")));
}

void TestOutput::missingDirectoryIsAnError()
{
    QString error;

    const QString target =
      Output::targetFilePath(QStringLiteral("/no-such-dir-for-fireshot-tests/out.png"), &error);

    QVERIFY(target.isEmpty());
    QVERIFY(!error.isEmpty());
}

void TestOutput::writtenFileIsAPngOfTheSameSize()
{
    QTemporaryDir dir;
    QImage image(37, 23, QImage::Format_ARGB32);
    image.fill(Qt::red);
    QString error;

    const QString target = Output::targetFilePath(dir.filePath(QStringLiteral("cap.png")), &error);
    QVERIFY(Output::writeToPath(image, target, &error));

    const QImage read(target);
    QCOMPARE(read.size(), QSize(37, 23));
    QCOMPARE(read.pixelColor(10, 10), QColor(Qt::red));
}

void TestOutput::copyPutsTheImageOnTheClipboard()
{
    QImage image(41, 29, QImage::Format_ARGB32);
    image.fill(Qt::blue);
    QString error;

    QVERIFY(Output::copyToClipboard(image, &error));

    // The offscreen platform keeps the clipboard in process, which shows the
    // call path works; it says nothing about keeping the content after exit.
    const QImage pasted = QGuiApplication::clipboard()->image();
    QCOMPARE(pasted.size(), QSize(41, 29));
    QCOMPARE(pasted.pixelColor(5, 5), QColor(Qt::blue));
}

// The capture window maps its UI state onto CaptureOptions; the mapping is
// what a wrong capture would start from, so it is tested directly.
class TestCaptureWindow : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void uiStateMapsToOptions();
    void defaultsAreUsable();
    void delayToggleTurnsFiveSecondsOnAndOff();
};

void TestCaptureWindow::uiStateMapsToOptions()
{
    CaptureWindow window;
    auto* mode = window.findChild<QComboBox*>(QStringLiteral("modeCombo"));
    auto* delay = window.findChild<QSpinBox*>(QStringLiteral("delaySpin"));
    auto* autocapture = window.findChild<QSpinBox*>(QStringLiteral("autocaptureSpin"));
    auto* clipboard = window.findChild<QCheckBox*>(QStringLiteral("clipboardCheck"));
    auto* save = window.findChild<QCheckBox*>(QStringLiteral("saveCheck"));
    auto* preview = window.findChild<QCheckBox*>(QStringLiteral("previewCheck"));
    auto* path = window.findChild<QLineEdit*>(QStringLiteral("pathEdit"));
    QVERIFY(mode && delay && autocapture && clipboard && save && preview && path);

    mode->setCurrentIndex(1);
    delay->setValue(3);
    autocapture->setValue(5);
    clipboard->setChecked(false);
    preview->setChecked(false);
    save->setChecked(true);
    path->setText(QStringLiteral("/tmp/fireshot-test-out"));

    const CaptureOptions options = window.optionsFromUi();
    QCOMPARE(options.mode, CaptureMode::Full);
    QCOMPARE(options.delayMilliseconds, 3000);
    QCOMPARE(options.autocaptureMilliseconds, 5000);
    QCOMPARE(options.clipboard, false);
    QCOMPARE(options.preview, false);
    QCOMPARE(options.savePath, QStringLiteral("/tmp/fireshot-test-out"));
}

void TestCaptureWindow::delayToggleTurnsFiveSecondsOnAndOff()
{
    CaptureWindow window;
    auto* toggle = window.findChild<QCheckBox*>(QStringLiteral("delayToggleCheck"));
    auto* delay = window.findChild<QSpinBox*>(QStringLiteral("delaySpin"));
    QVERIFY(toggle && delay);

    QCOMPARE(delay->value(), 0);
    QCOMPARE(toggle->isChecked(), false);

    toggle->setChecked(true);
    QCOMPARE(delay->value(), 5);
    QCOMPARE(window.optionsFromUi().delayMilliseconds, 5000);

    // Seconds stay adjustable while the toggle is on.
    delay->setValue(7);
    QCOMPARE(window.optionsFromUi().delayMilliseconds, 7000);
    QCOMPARE(toggle->isChecked(), true);

    toggle->setChecked(false);
    QCOMPARE(delay->value(), 0);
    QCOMPARE(window.optionsFromUi().delayMilliseconds, 0);
}

void TestCaptureWindow::defaultsAreUsable()
{
    CaptureWindow window;

    const CaptureOptions options = window.optionsFromUi();

    QCOMPARE(options.mode, CaptureMode::Gui);
    QCOMPARE(options.delayMilliseconds, 0);
    QCOMPARE(options.autocaptureMilliseconds, 0);
    // F0: a drag must not silently auto-commit; the preview lets the user decide.
    QCOMPARE(options.clipboard, false);
    QCOMPARE(options.preview, true);
}

// The post-capture preview window: buttons and shortcuts raise the right signal.
void TestOutput::writeUniquePngCreatesPrivateFileAndNumbers()
{
    QTemporaryDir dir;
    QImage image(20, 10, QImage::Format_ARGB32);
    image.fill(Qt::red);
    QString error;
    const QString first =
      Output::writeUniquePng(image, dir.filePath(QStringLiteral("shot.png")), &error);
    QVERIFY2(!first.isEmpty(), qPrintable(error));
    const QFileDevice::Permissions perms = QFileInfo(first).permissions();
    QVERIFY(perms.testFlag(QFileDevice::ReadOwner));
    QVERIFY(perms.testFlag(QFileDevice::WriteOwner));
    const QFileDevice::Permissions groupOther =
      QFileDevice::ReadGroup | QFileDevice::WriteGroup | QFileDevice::ExeGroup
      | QFileDevice::ReadOther | QFileDevice::WriteOther | QFileDevice::ExeOther;
    QVERIFY((perms & groupOther) == 0);
    const QString second =
      Output::writeUniquePng(image, dir.filePath(QStringLiteral("shot.png")), &error);
    QVERIFY(second != first);
    QVERIFY(second.endsWith(QStringLiteral("shot-1.png")));
}

void TestOutput::writeUniquePngDoesNotFollowSymlink()
{
    QTemporaryDir dir;
    const QString target = dir.filePath(QStringLiteral("target.txt"));
    QFile file(target);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("keep");
    file.close();
    const QString link = dir.filePath(QStringLiteral("link.png"));
    QFile::link(target, link);
    QVERIFY(QFileInfo(link).isSymLink());

    QImage image(20, 10, QImage::Format_ARGB32);
    image.fill(Qt::blue);
    QString error;
    const QString written = Output::writeUniquePng(image, link, &error);
    QVERIFY(written != link);
    QFile check(target);
    QVERIFY(check.open(QIODevice::ReadOnly));
    QCOMPARE(check.readAll(), QByteArray("keep"));
}

void TestOutput::sanitizeForExportStripsText()
{
    QImage image(20, 10, QImage::Format_ARGB32);
    image.fill(Qt::red);
    image.setText(QStringLiteral("Comment"), QStringLiteral("secret"));
    QVERIFY(!image.textKeys().isEmpty());
    const QImage clean = Output::sanitizeForExport(image);
    QVERIFY(clean.textKeys().isEmpty());
}

void TestOutput::sanitizeHandlesIndexedAndMono()
{
    QImage indexed(8, 8, QImage::Format_Indexed8);
    indexed.setColorCount(2);
    indexed.setColor(0, qRgb(0, 0, 0));
    indexed.setColor(1, qRgb(255, 0, 0));
    indexed.fill(1);
    const QImage cleanIndexed = Output::sanitizeForExport(indexed);
    QVERIFY(!cleanIndexed.isNull());
    QCOMPARE(cleanIndexed.pixelColor(0, 0), QColor(255, 0, 0));

    QImage mono(8, 8, QImage::Format_Mono);
    mono.setColorCount(2);
    mono.setColor(0, qRgb(0, 0, 0));
    mono.setColor(1, qRgb(255, 255, 255));
    mono.fill(0);
    QCOMPARE(mono.pixelColor(0, 0), QColor(Qt::black));
    const QImage cleanMono = Output::sanitizeForExport(mono);
    QVERIFY(!cleanMono.isNull());
    QCOMPARE(cleanMono.pixelColor(0, 0), QColor(Qt::black));
}

class TestPreviewWindow : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void copyButtonRaisesCopyRequested();
    void saveButtonRaisesSaveRequested();
    void closeButtonRejects();
    void shortcutsRaiseTheSameSignals();
    void historyStripShowsTheCurrentCapture();
    void historyEntryStaysUnder250kb();
    void rectangleToolMarksTheRenderedImageAndUndoRemovesIt();
    void redoRestoresAnUndoneShape();
    void autoCloseCheckboxGatesClosing();
    void themeToggleDefaultsToLightAndSwitches();
    void editorWindowHasFixedSize();
    void discardDeletesTheHistoryEntry();
    void recordHistoryFalseAddsNothing();
    void redactPaintsSolidBlack();
    void redactedSaveReplacesHistoryEntry();
};

void TestPreviewWindow::copyButtonRaisesCopyRequested()
{
    QImage image(40, 30, QImage::Format_ARGB32);
    image.fill(Qt::red);
    PreviewWindow window(image);
    window.show();
    QSignalSpy copySpy(&window, &PreviewWindow::copyRequested);
    auto* button = window.findChild<QPushButton*>(QStringLiteral("copyButton"));
    QVERIFY(button);
    QTest::mouseClick(button, Qt::LeftButton);
    QCOMPARE(copySpy.count(), 1);
}

void TestPreviewWindow::saveButtonRaisesSaveRequested()
{
    QImage image(40, 30, QImage::Format_ARGB32);
    PreviewWindow window(image);
    window.show();
    QSignalSpy saveSpy(&window, &PreviewWindow::saveRequested);
    auto* button = window.findChild<QPushButton*>(QStringLiteral("saveButton"));
    QVERIFY(button);
    QTest::mouseClick(button, Qt::LeftButton);
    QCOMPARE(saveSpy.count(), 1);
}

void TestPreviewWindow::closeButtonRejects()
{
    QImage image(40, 30, QImage::Format_ARGB32);
    PreviewWindow window(image);
    window.show();
    QSignalSpy rejectedSpy(&window, &QDialog::rejected);
    auto* button = window.findChild<QPushButton*>(QStringLiteral("closeButton"));
    QVERIFY(button);
    QTest::mouseClick(button, Qt::LeftButton);
    QCOMPARE(rejectedSpy.count(), 1);
}

void TestPreviewWindow::shortcutsRaiseTheSameSignals()
{
    QImage image(40, 30, QImage::Format_ARGB32);
    PreviewWindow window(image);
    window.show();
    QSignalSpy copySpy(&window, &PreviewWindow::copyRequested);
    QSignalSpy saveSpy(&window, &PreviewWindow::saveRequested);
    QSignalSpy rejectedSpy(&window, &QDialog::rejected);

    QTest::keyClick(&window, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(copySpy.count(), 1);
    QTest::keyClick(&window, Qt::Key_S, Qt::ControlModifier);
    QCOMPARE(saveSpy.count(), 1);
    QTest::keyClick(&window, Qt::Key_Escape);
    QCOMPARE(rejectedSpy.count(), 1);
}

void TestPreviewWindow::historyStripShowsTheCurrentCapture()
{
    QImage image(60, 40, QImage::Format_ARGB32);
    image.fill(Qt::green);
    PreviewWindow window(image);
    window.show();
    auto* list = window.findChild<QListWidget*>(QStringLiteral("historyList"));
    QVERIFY(list);
    QVERIFY(list->count() >= 1);
    // The newest entry is the capture that opened the window.
    QVERIFY(list->item(0)->data(Qt::UserRole).toString().endsWith(QStringLiteral(".png")));
}

void TestPreviewWindow::historyEntryStaysUnder250kb()
{
    // Noise does not compress well, so the PNG is far above the cap and the
    // JPEG fallback has to bring it under.
    QImage big(1200, 800, QImage::Format_RGB32);
    QRandomGenerator rng(1234);
    for (int y = 0; y < big.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(big.scanLine(y));
        for (int x = 0; x < big.width(); ++x) {
            line[x] = rng.generate();
        }
    }
    PreviewWindow window(big);
    window.show();
    auto* list = window.findChild<QListWidget*>(QStringLiteral("historyList"));
    QVERIFY(list);
    QVERIFY(list->count() >= 1);
    const QString path = list->item(0)->data(Qt::UserRole).toString();
    QVERIFY(QFileInfo(path).size() <= 250 * 1024);
}

void TestPreviewWindow::rectangleToolMarksTheRenderedImageAndUndoRemovesIt()
{
    QImage image(200, 120, QImage::Format_ARGB32);
    image.fill(Qt::black);
    PreviewWindow window(image);
    window.show();
    QTest::qWait(50);

    auto* rectButton = window.findChild<QToolButton*>(QStringLiteral("rectButton"));
    QVERIFY(rectButton);
    QTest::mouseClick(rectButton, Qt::LeftButton);

    auto* canvas = window.findChild<QWidget*>(QStringLiteral("canvas"));
    QVERIFY(canvas);
    const QPoint centre = canvas->rect().center();
    QTest::mousePress(canvas, Qt::LeftButton, Qt::NoModifier, centre - QPoint(60, 40));
    QTest::mouseMove(canvas, centre + QPoint(60, 40));
    QTest::mouseRelease(canvas, Qt::LeftButton, Qt::NoModifier, centre + QPoint(60, 40));

    QVERIFY(window.renderedImage() != image);

    auto* undoButton = window.findChild<QToolButton*>(QStringLiteral("undoButton"));
    QVERIFY(undoButton);
    QTest::mouseClick(undoButton, Qt::LeftButton);
    QCOMPARE(window.renderedImage(), image);
}

void TestPreviewWindow::editorWindowHasFixedSize()
{
    QImage image(60, 40, QImage::Format_ARGB32);
    image.fill(Qt::gray);
    PreviewWindow window(image);
    window.show();
    // Same window size for any capture size: min == max == fixed.
    QCOMPARE(window.minimumSize(), window.maximumSize());
    QCOMPARE(window.size(), QSize(1100, 760));
}

void TestPreviewWindow::themeToggleDefaultsToLightAndSwitches()
{
    QImage image(60, 40, QImage::Format_ARGB32);
    image.fill(Qt::gray);
    PreviewWindow window(image);
    window.show();
    auto* box = window.findChild<QCheckBox*>(QStringLiteral("themeToggle"));
    QVERIFY(box);
    QVERIFY(!box->isChecked());                       // light is the default
    QVERIFY(window.styleSheet().contains(QStringLiteral("#f3f0ec")));
    box->setChecked(true);
    QVERIFY(window.styleSheet().contains(QStringLiteral("#1c1815")));
    box->setChecked(false);
    QVERIFY(window.styleSheet().contains(QStringLiteral("#f3f0ec")));
}

void TestPreviewWindow::autoCloseCheckboxGatesClosing()
{
    QImage image(60, 40, QImage::Format_ARGB32);
    image.fill(Qt::green);
    PreviewWindow window(image);
    window.show();
    auto* box = window.findChild<QCheckBox*>(QStringLiteral("autoCloseCheck"));
    QVERIFY(box);
    QVERIFY(box->isChecked()); // default on

    box->setChecked(false);
    window.confirmAndClose(QStringLiteral("Copied"), 40);
    QTest::qWait(200);
    QVERIFY(window.isVisible()); // stays open

    box->setChecked(true);
    window.confirmAndClose(QStringLiteral("Copied"), 40);
    QTRY_VERIFY_WITH_TIMEOUT(!window.isVisible(), 1000); // closes itself
}

void TestPreviewWindow::redoRestoresAnUndoneShape()
{
    QImage image(200, 120, QImage::Format_ARGB32);
    image.fill(Qt::black);
    PreviewWindow window(image);
    window.show();
    QTest::qWait(50);

    QTest::mouseClick(window.findChild<QToolButton*>(QStringLiteral("rectButton")), Qt::LeftButton);
    auto* canvas = window.findChild<QWidget*>(QStringLiteral("canvas"));
    QVERIFY(canvas);
    const QPoint centre = canvas->rect().center();
    QTest::mousePress(canvas, Qt::LeftButton, Qt::NoModifier, centre - QPoint(60, 40));
    QTest::mouseMove(canvas, centre + QPoint(60, 40));
    QTest::mouseRelease(canvas, Qt::LeftButton, Qt::NoModifier, centre + QPoint(60, 40));
    QVERIFY(window.renderedImage() != image);

    QTest::mouseClick(window.findChild<QToolButton*>(QStringLiteral("undoButton")), Qt::LeftButton);
    QCOMPARE(window.renderedImage(), image);

    QTest::mouseClick(window.findChild<QToolButton*>(QStringLiteral("redoButton")), Qt::LeftButton);
    QVERIFY(window.renderedImage() != image);
}

void TestPreviewWindow::discardDeletesTheHistoryEntry()
{
    const QDir dir(PreviewWindow::historyDirectory());
    const QStringList filters = { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") };
    const int before = dir.entryList(filters, QDir::Files | QDir::NoSymLinks).size();

    QImage image(60, 40, QImage::Format_ARGB32);
    image.fill(Qt::blue);
    PreviewWindow window(image);
    window.show();
    QTRY_VERIFY(dir.entryList(filters, QDir::Files | QDir::NoSymLinks).size() == before + 1);

    window.close(); // Discard via Close button / window close (QDialog::closeEvent -> reject)
    QTRY_VERIFY(dir.entryList(filters, QDir::Files | QDir::NoSymLinks).size() == before);
}

void TestPreviewWindow::recordHistoryFalseAddsNothing()
{
    const QDir dir(PreviewWindow::historyDirectory());
    const QStringList filters = { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") };
    const int before = dir.entryList(filters, QDir::Files | QDir::NoSymLinks).size();

    QImage image(60, 40, QImage::Format_ARGB32);
    image.fill(Qt::green);
    PreviewWindow window(image, nullptr, false);
    window.show();

    QCOMPARE(dir.entryList(filters, QDir::Files | QDir::NoSymLinks).size(), before);
}

void TestPreviewWindow::redactPaintsSolidBlack()
{
    QImage image(200, 120, QImage::Format_ARGB32);
    image.fill(Qt::white);
    PreviewWindow window(image);
    window.show();
    QTest::qWait(50);

    auto* redact = window.findChild<QToolButton*>(QStringLiteral("redactButton"));
    QVERIFY(redact);
    QTest::mouseClick(redact, Qt::LeftButton);

    auto* canvas = window.findChild<QWidget*>(QStringLiteral("canvas"));
    QVERIFY(canvas);
    const QPoint centre = canvas->rect().center();
    QTest::mousePress(canvas, Qt::LeftButton, Qt::NoModifier, centre - QPoint(40, 30));
    QTest::mouseMove(canvas, centre + QPoint(40, 30));
    QTest::mouseRelease(canvas, Qt::LeftButton, Qt::NoModifier, centre + QPoint(40, 30));

    const QImage rendered = window.renderedImage();
    QCOMPARE(rendered.pixelColor(rendered.width() / 2, rendered.height() / 2), QColor(17, 17, 17));
}

void TestPreviewWindow::redactedSaveReplacesHistoryEntry()
{
    const QDir dir(PreviewWindow::historyDirectory());
    const QStringList filters = { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") };
    const QStringList before = dir.entryList(filters, QDir::Files | QDir::NoSymLinks);

    QImage image(200, 120, QImage::Format_ARGB32);
    image.fill(Qt::white);
    PreviewWindow window(image);
    window.show();
    QTest::qWait(30);

    QString original;
    for (const QString& name : dir.entryList(filters, QDir::Files | QDir::NoSymLinks)) {
        if (!before.contains(name)) {
            original = dir.filePath(name);
        }
    }
    QVERIFY(!original.isEmpty());

    QTemporaryDir outDir;
    window.wireDefaultActions(outDir.path());

    auto* redact = window.findChild<QToolButton*>(QStringLiteral("redactButton"));
    QVERIFY(redact);
    QTest::mouseClick(redact, Qt::LeftButton);
    auto* canvas = window.findChild<QWidget*>(QStringLiteral("canvas"));
    QVERIFY(canvas);
    const QPoint centre = canvas->rect().center();
    QTest::mousePress(canvas, Qt::LeftButton, Qt::NoModifier, centre - QPoint(40, 30));
    QTest::mouseMove(canvas, centre + QPoint(40, 30));
    QTest::mouseRelease(canvas, Qt::LeftButton, Qt::NoModifier, centre + QPoint(40, 30));

    auto* saveButton = window.findChild<QPushButton*>(QStringLiteral("saveButton"));
    QVERIFY(saveButton);
    QTest::mouseClick(saveButton, Qt::LeftButton);
    QTest::qWait(50);

    // The old unredacted history entry must be gone or overwritten with redacted pixels.
    if (QFileInfo::exists(original)) {
        const QImage oldImage(original);
        QCOMPARE(oldImage.pixelColor(oldImage.width() / 2, oldImage.height() / 2),
                 QColor(17, 17, 17));
    }
    const QString latest = PreviewWindow::latestHistoryImage();
    QVERIFY(!latest.isEmpty());
    const QImage latestImage(latest);
    QCOMPARE(latestImage.pixelColor(latestImage.width() / 2, latestImage.height() / 2),
             QColor(17, 17, 17));
}

// One main for all test classes; QTEST_MAIN would define it more than once.
int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    int status = 0;
    {
        TestCaptureGeometry tests;
        status |= QTest::qExec(&tests, argc, argv);
    }
    {
        TestRegionSelector tests;
        status |= QTest::qExec(&tests, argc, argv);
    }
    {
        TestOutput tests;
        status |= QTest::qExec(&tests, argc, argv);
    }
    {
        TestCaptureWindow tests;
        status |= QTest::qExec(&tests, argc, argv);
    }
    {
        TestPreviewWindow tests;
        status |= QTest::qExec(&tests, argc, argv);
    }
    return status;
}

#include "tst_capture.moc"
