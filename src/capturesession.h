#ifndef FIRESHOT_CAPTURESESSION_H
#define FIRESHOT_CAPTURESESSION_H

#include "capturegeometry.h"
#include "regionselector.h"

#include <QObject>
#include <QString>

class CountdownBadge;
class CountdownController;
class QTimer;

enum class CaptureMode { Gui, Full, Screen };

// Auto shows the overlay whenever there is a delay; Never disables it.
enum class CountdownPolicy { Auto, Never };

struct CaptureOptions
{
    CaptureMode mode = CaptureMode::Gui;
    // Monitor to capture in Screen mode, counted from 0. -1 is the monitor
    // under the pointer.
    int screenIndex = -1;
    int delayMilliseconds = 0;
    // Pause between hiding the countdown overlay and capturing, so the overlay
    // is gone from the image.
    int settleMilliseconds = 250;
    CountdownPolicy countdown = CountdownPolicy::Auto;
    // Directory or PNG file to save to. Empty means no file.
    QString savePath;
    bool clipboard = false;
    // Write the PNG capture to standard output.
    bool raw = false;
};

// Runs one capture from start to exit code: optional countdown, screen grab,
// optional region selection, then output.
class CaptureSession : public QObject
{
    Q_OBJECT
public:
    enum ExitCode { ExitSuccess = 0, ExitFailure = 2, ExitCancelled = 3 };

    explicit CaptureSession(const CaptureOptions& options, QObject* parent = nullptr);

    void start();

signals:
    void done(int exitCode);

private:
    void captureAfterSettle();
    void capture();
    void onCaptured(const ScreenCapture& capture);
    void onCaptureFailed(const QString& message);
    void selectRegion(const ScreenCapture& capture);
    void deliver(const QImage& image, RegionSelector::Action action);
    void finish(int exitCode);

    const CaptureOptions m_options;
    CountdownController* m_controller = nullptr;
    CountdownBadge* m_badge = nullptr;
    RegionSelector* m_selector = nullptr;
    QTimer* m_captureWatchdog = nullptr;
    ScreenCapture m_capture;
    bool m_finished = false;
};

#endif
