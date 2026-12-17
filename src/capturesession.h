#ifndef FIRESHOT_CAPTURESESSION_H
#define FIRESHOT_CAPTURESESSION_H

#include "capturegeometry.h"
#include "regionselector.h"

#include <QObject>
#include <QPointer>
#include <QString>

class CountdownBadge;
class CountdownController;
class QTimer;
class ScreenGrabber;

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
    // Auto-capture: after the region is dragged, wait this long (anchored
    // countdown on the region) and re-capture the same region. 0 = off.
    int autocaptureMilliseconds = 0;
    CountdownPolicy countdown = CountdownPolicy::Auto;
    // Directory or PNG file to save to. Empty means no file.
    QString savePath;
    bool clipboard = false;
    // Write the PNG capture to standard output.
    bool raw = false;
    // F6a: after a capture show a preview window with Copy / Save / Close
    // instead of writing or copying straight away.
    bool preview = false;
    // Store the capture in the local editor history (default on).
    bool recordHistory = true;
};

// Runs one capture from start to exit code: optional countdown, screen grab,
// optional region selection, then output.
class CaptureSession : public QObject
{
    Q_OBJECT
public:
    enum ExitCode { ExitSuccess = 0, ExitFailure = 2, ExitCancelled = 3 };

    explicit CaptureSession(const CaptureOptions& options, QObject* parent = nullptr);
    ~CaptureSession() override;

    void start();

signals:
    void done(int exitCode);

private:
    void captureAfterSettle();
    void capture();
    void onCaptured(const ScreenCapture& capture);
    void onCaptureFailed(const QString& message);
    void selectRegion(const ScreenCapture& capture);
    void onAutocaptureRequested(const QRect& desktopRegion, RegionSelector::Action action);
    void deliver(const QImage& image, RegionSelector::Action action);
    void showPreview(const QImage& image);
    // Ends the session after a short pause so a clipboard manager has time to
    // take the image before the process exits.
    void finishAfterClipboardGrace();
    void finish(int exitCode);

    const CaptureOptions m_options;
    CountdownController* m_controller = nullptr;
    QPointer<CountdownBadge> m_badge;
    QPointer<RegionSelector> m_selector;
    QPointer<ScreenGrabber> m_grabber;
    QTimer* m_captureWatchdog = nullptr;
    ScreenCapture m_capture;
    // Pending auto-capture: the region to re-capture and the action for its
    // delivery, set when the region countdown ends.
    QRect m_autocaptureRegion;
    RegionSelector::Action m_autocaptureAction = RegionSelector::Action::Copy;
    bool m_regrabPending = false;
    bool m_finished = false;
};

#endif
