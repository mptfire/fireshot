#ifndef FIRESHOT_CAPTUREWINDOW_H
#define FIRESHOT_CAPTUREWINDOW_H

#include "capturesession.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QLineEdit;
class QPushButton;
class QSpinBox;

// Snagit-style capture window: pick mode, delay, auto-snap and outputs, then
// one button starts the capture. Opening it — the menu entry or
// `fireshot launcher` — is the desktop-friendly alternative to running
// commands. The window hides itself while a capture runs and closes when
// the capture session has finished, so the application exits fully.
// afterwards, so several captures can be taken in a row.
class CaptureWindow : public QDialog
{
    Q_OBJECT
public:
    explicit CaptureWindow(QWidget* parent = nullptr);

    // The options the current UI state maps to. Public so tests can check the
    // mapping without starting a capture.
    CaptureOptions optionsFromUi() const;

protected:
    void showEvent(QShowEvent* event) override;

private Q_SLOTS:
    void onCaptureClicked();
    void onCaptureDone(int exitCode);
    void refreshMonitors();

private:
    QComboBox* m_mode;
    QComboBox* m_monitor;
    QSpinBox* m_delay;
    QCheckBox* m_delayToggle;
    QSpinBox* m_autocapture;
    QCheckBox* m_clipboard;
    QCheckBox* m_save;
    QCheckBox* m_preview;
    QLineEdit* m_path;
    QPushButton* m_capture;
};

#endif
