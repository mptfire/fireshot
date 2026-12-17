#include "capturesession.h"

#include "countdownbadge.h"
#include "countdowncontroller.h"
#include "output.h"
#include "previewwindow.h"
#include "screengrabber.h"

#include <QCursor>
#include <QGuiApplication>
#include <QScreen>
#include <QTimer>

#include <cstdio>

namespace {
// The portal may show a consent dialog; give the user time to answer it.
constexpr int CaptureTimeoutMs = 3 * 60 * 1000;
// Klipper (and other clipboard managers) need a moment to grab a newly set
// clipboard image; exiting in the same event-loop turn loses it.
constexpr int ClipboardGraceMs = 300;

void report(const QString& text)
{
    std::fprintf(stderr, "fireshot: %s\n", qPrintable(text));
}

QScreen* currentScreen()
{
    if (QScreen* screen = QGuiApplication::screenAt(QCursor::pos())) {
        return screen;
    }
    return QGuiApplication::primaryScreen();
}

QScreen* screenByIndex(int index)
{
    const QList<QScreen*> screens = QGuiApplication::screens();
    if (index < 0) {
        return currentScreen();
    }
    return index < screens.size() ? screens.at(index) : nullptr;
}
} // namespace

CaptureSession::CaptureSession(const CaptureOptions& options, QObject* parent)
  : QObject(parent)
  , m_options(options)
{
}

void CaptureSession::start()
{
    if (m_options.delayMilliseconds <= 0) {
        // The launcher window may have just been hidden; give the compositor
        // the same settle pause the countdown path gets before grabbing.
        QTimer::singleShot(qMax(0, m_options.settleMilliseconds), this, &CaptureSession::capture);
        return;
    }

    m_controller = new CountdownController(this);
    connect(m_controller, &CountdownController::finished, this, &CaptureSession::captureAfterSettle);
    connect(m_controller, &CountdownController::cancelled, this, [this] {
        report(tr("Capture cancelled."));
        finish(ExitCancelled);
    });

    if (m_options.countdown != CountdownPolicy::Never) {
        m_badge = new CountdownBadge(m_controller);
        connect(m_badge, &CountdownBadge::cancelRequested, m_controller, &CountdownController::cancel);
        m_badge->placeOn(currentScreen());
        m_badge->show();
    }
    m_controller->start(m_options.delayMilliseconds);
}

void CaptureSession::captureAfterSettle()
{
    // The badge is hidden by now. The compositor needs a moment to drop it
    // from what it shows, and the capture must not contain it.
    QTimer::singleShot(qMax(0, m_options.settleMilliseconds), this, &CaptureSession::capture);
}

void CaptureSession::capture()
{
    auto* grabber = new ScreenGrabber(this);
    connect(grabber, &ScreenGrabber::finished, this, &CaptureSession::onCaptured);
    connect(grabber, &ScreenGrabber::failed, this, &CaptureSession::onCaptureFailed);

    // An F2 re-grab runs capture() twice on the same session: the previous
    // watchdog must go, or timers leak and double-fire.
    if (m_captureWatchdog) {
        m_captureWatchdog->stop();
        delete m_captureWatchdog;
        m_captureWatchdog = nullptr;
    }
    m_captureWatchdog = new QTimer(this);
    m_captureWatchdog->setSingleShot(true);
    connect(m_captureWatchdog, &QTimer::timeout, this, [this] {
        onCaptureFailed(tr("The screen capture did not complete in time."));
    });
    m_captureWatchdog->start(CaptureTimeoutMs);

    grabber->grabAll();
}

void CaptureSession::onCaptured(const ScreenCapture& capture)
{
    if (m_captureWatchdog) {
        m_captureWatchdog->stop();
    }
    if (capture.isNull()) {
        onCaptureFailed(tr("The screen capture is empty."));
        return;
    }

    if (m_regrabPending) {
        // Auto-capture: the region countdown ended, the screen was grabbed
        // again — deliver the same region from the fresh grab.
        m_regrabPending = false;
        const QImage image = crop(capture, m_autocaptureRegion & capture.geometry);
        if (image.isNull()) {
            onCaptureFailed(tr("The re-captured region is outside the capture."));
            return;
        }
        deliver(image, m_autocaptureAction);
        return;
    }

    if (m_options.mode == CaptureMode::Gui) {
        selectRegion(capture);
        return;
    }

    QRect target = capture.geometry;
    if (m_options.mode == CaptureMode::Screen) {
        QScreen* screen = screenByIndex(m_options.screenIndex);
        if (!screen) {
            onCaptureFailed(tr("There is no monitor number %1.").arg(m_options.screenIndex));
            return;
        }
        target = screen->geometry();
    }
    deliver(crop(capture, target & capture.geometry), RegionSelector::Action::Copy);
}

void CaptureSession::onAutocaptureRequested(const QRect& desktopRegion, RegionSelector::Action action)
{
    // The selector is already hidden. The compositor needs a moment to drop
    // it from what it shows, then the screen is grabbed again.
    m_selector->deleteLater();
    m_selector = nullptr;
    m_autocaptureRegion = desktopRegion;
    m_autocaptureAction = action;
    m_regrabPending = true;
    QTimer::singleShot(qMax(0, m_options.settleMilliseconds), this, &CaptureSession::capture);
}

void CaptureSession::onCaptureFailed(const QString& message)
{
    report(message);
    finish(ExitFailure);
}

void CaptureSession::selectRegion(const ScreenCapture& capture)
{
    m_capture = capture;

    // With an output chosen on the command line, or a preview following, a
    // finished drag is enough.
    std::optional<RegionSelector::Action> autoAccept;
    if (m_options.preview || !m_options.savePath.isEmpty() || m_options.clipboard) {
        autoAccept = RegionSelector::Action::Copy;
    }

    m_selector = new RegionSelector(capture,
                                    currentScreen()->geometry(),
                                    autoAccept,
                                    m_options.autocaptureMilliseconds);
    connect(m_selector, &RegionSelector::regionChosen, this, [this](const QRect& region, RegionSelector::Action action) {
        m_selector->deleteLater();
        m_selector = nullptr;
        const QImage image = crop(m_capture, region);
        if (image.isNull()) {
            onCaptureFailed(tr("The selected region is outside the capture."));
            return;
        }
        deliver(image, action);
    });
    connect(m_selector,
            &RegionSelector::autocaptureRequested,
            this,
            &CaptureSession::onAutocaptureRequested);
    connect(m_selector, &RegionSelector::cancelled, this, [this] {
        m_selector->deleteLater();
        m_selector = nullptr;
        report(tr("Capture cancelled."));
        finish(ExitCancelled);
    });
    m_selector->showFullScreenOnScreen();
}

void CaptureSession::deliver(const QImage& image, RegionSelector::Action action)
{
    // F6a: the preview replaces the immediate write/copy. --raw stays direct
    // because it exists for scripts.
    if (m_options.preview && !m_options.raw) {
        showPreview(image);
        return;
    }

    // In Gui mode without a flag, the key the user pressed decides.
    const bool chosenInGui = m_options.mode == CaptureMode::Gui;
    const bool save = !m_options.savePath.isEmpty() || (chosenInGui && action == RegionSelector::Action::Save);
    const bool copy = m_options.clipboard || (chosenInGui && action == RegionSelector::Action::Copy);

    bool ok = true;
    QString error;
    if (save) {
        const QString requested =
          m_options.savePath.isEmpty() ? Output::defaultDirectory() : m_options.savePath;
        const QString target = Output::targetFilePath(requested, &error);
        if (target.isEmpty() || !Output::writeToPath(image, target, &error)) {
            ok = false;
        } else {
            report(tr("Saved to %1").arg(target));
        }
    }
    if (copy) {
        if (Output::copyToClipboard(image, &error)) {
            report(tr("Copied to the clipboard."));
        } else {
            ok = false;
        }
    }
    if (m_options.raw && !Output::writePngToStdout(image, &error)) {
        ok = false;
    }
    if (!ok) {
        report(error);
        finish(ExitFailure);
        return;
    }
    if (copy) {
        finishAfterClipboardGrace();
    } else {
        finish(ExitSuccess);
    }
}

void CaptureSession::showPreview(const QImage& image)
{
    auto* preview = new PreviewWindow(image);
    preview->setAttribute(Qt::WA_DeleteOnClose);

    connect(preview, &PreviewWindow::copyRequested, this, [this, preview](const QImage& annotated) {
        QString error;
        if (!Output::copyToClipboard(annotated, &error)) {
            report(error);
            return;
        }
        report(tr("Copied to the clipboard."));
        // A short confirmation in the editor, then close; the process stays long
        // enough for a clipboard manager to take the image.
        preview->confirmAndClose(tr("Copied to clipboard"));
        QTimer::singleShot(1000, this, [this] { finish(ExitSuccess); });
    });
    connect(preview, &PreviewWindow::saveRequested, this, [this, preview](const QImage& annotated) {
        QString error;
        const QString target = Output::targetFilePath(Output::defaultDirectory(), &error);
        if (target.isEmpty() || !Output::writeToPath(annotated, target, &error)) {
            report(error);
            return;
        }
        report(tr("Saved to %1").arg(target));
        preview->accept();
        finish(ExitSuccess);
    });
    // Closing the window or pressing Escape is a discard.
    connect(preview, &QDialog::rejected, this, [this] {
        report(tr("Capture discarded."));
        finish(ExitCancelled);
    });

    preview->show();
    preview->raise();
    preview->activateWindow();
}

void CaptureSession::finishAfterClipboardGrace()
{
    QTimer::singleShot(ClipboardGraceMs, this, [this] { finish(ExitSuccess); });
}

void CaptureSession::finish(int exitCode)
{
    if (m_finished) {
        return;
    }
    m_finished = true;
    if (m_captureWatchdog) {
        m_captureWatchdog->stop();
    }
    emit done(exitCode);
}
