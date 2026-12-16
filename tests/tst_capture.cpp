#include "capturegeometry.h"
#include "regionselector.h"

#include <QColor>
#include <QApplication>
#include <QImage>
#include <QPixmap>
#include <QSignalSpy>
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
    void arrowKeysMoveAndResizeTheSelection();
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

// One main for both test classes; QTEST_MAIN would define it twice.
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
    return status;
}

#include "tst_capture.moc"
