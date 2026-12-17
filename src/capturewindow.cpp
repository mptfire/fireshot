#include "capturewindow.h"

#include "output.h"
#include "previewwindow.h"

#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QCursor>
#include <QFileDialog>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QScreen>
#include <QShowEvent>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

namespace {
const char* CaptureButtonStyle = R"(
QPushButton#captureButton {
    background: #ff6a3d;
    color: #1a0e08;
    font-size: 17px;
    font-weight: 700;
    padding: 16px;
    border: none;
    border-radius: 10px;
}
QPushButton#captureButton:hover { background: #ff7f57; }
)";
}

CaptureWindow::CaptureWindow(QWidget* parent)
  : QDialog(parent)
{
    setWindowTitle(tr("Fireshot"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/hicolor/64x64/apps/org.fireshot.Fireshot.png")));

    m_mode = new QComboBox(this);
    m_mode->setObjectName(QStringLiteral("modeCombo"));
    auto uiIcon = [](const char* name) {
        return QIcon(QStringLiteral(":/icons/ui/png/%1-24.png").arg(QLatin1String(name)));
    };
    m_mode->addItem(uiIcon("region"), tr("Rectangular region"), int(CaptureMode::Gui));
    m_mode->addItem(uiIcon("fullscreen"), tr("Full screen (all monitors)"), int(CaptureMode::Full));
    m_mode->addItem(uiIcon("monitor"), tr("One monitor"), int(CaptureMode::Screen));

    m_monitor = new QComboBox(this);
    m_monitor->setObjectName(QStringLiteral("monitorCombo"));

    m_delay = new QSpinBox(this);
    m_delay->setObjectName(QStringLiteral("delaySpin"));
    m_delay->setRange(0, 60);
    m_delay->setSuffix(tr(" s"));
    m_delay->setSpecialValueText(tr("No delay"));

    // Quick switch: 5 s on/off, seconds still adjustable in the spin box.
    m_delayToggle = new QCheckBox(tr("5 s"), this);
    m_delayToggle->setObjectName(QStringLiteral("delayToggleCheck"));
    m_delayToggle->setToolTip(tr("Turn a 5 second delay on or off; the seconds stay adjustable"));
    connect(m_delayToggle, &QCheckBox::toggled, this, [this](bool on) {
        if (on) {
            if (m_delay->value() == 0) {
                m_delay->setValue(5);
            }
        } else {
            m_delay->setValue(0);
        }
    });
    connect(m_delay,
            QOverload<int>::of(&QSpinBox::valueChanged),
            this,
            [this](int value) {
                const QSignalBlocker blocker(m_delayToggle);
                m_delayToggle->setChecked(value > 0);
            });

    m_autocapture = new QSpinBox(this);
    m_autocapture->setObjectName(QStringLiteral("autocaptureSpin"));
    m_autocapture->setRange(0, 60);
    m_autocapture->setSuffix(tr(" s"));
    m_autocapture->setSpecialValueText(tr("Off"));

    m_clipboard = new QCheckBox(tr("Copy to clipboard"), this);
    m_clipboard->setObjectName(QStringLiteral("clipboardCheck"));

    m_save = new QCheckBox(tr("Save to folder"), this);
    m_save->setObjectName(QStringLiteral("saveCheck"));

    m_preview = new QCheckBox(tr("Show preview after capture"), this);
    m_preview->setObjectName(QStringLiteral("previewCheck"));
    m_preview->setChecked(true);

    m_path = new QLineEdit(Output::defaultDirectory(), this);
    m_path->setObjectName(QStringLiteral("pathEdit"));

    auto* browse = new QPushButton(tr("Browse..."), this);
    connect(browse, &QPushButton::clicked, this, [this] {
        const QString dir =
          QFileDialog::getExistingDirectory(this, tr("Save folder"), m_path->text());
        if (!dir.isEmpty()) {
            m_path->setText(dir);
        }
    });

    connect(m_mode,
            &QComboBox::currentIndexChanged,
            this,
            [this] {
                const int mode = m_mode->currentData().toInt();
                m_monitor->setEnabled(mode == int(CaptureMode::Screen));
                m_autocapture->setEnabled(mode == int(CaptureMode::Gui));
            });

    m_capture = new QPushButton(tr("Capture"), this);
    m_capture->setObjectName(QStringLiteral("captureButton"));
    m_capture->setStyleSheet(QLatin1String(CaptureButtonStyle));
    connect(m_capture, &QPushButton::clicked, this, &CaptureWindow::onCaptureClicked);

    auto* saveRow = new QHBoxLayout;
    saveRow->addWidget(m_path, 1);
    saveRow->addWidget(browse);

    auto* form = new QFormLayout;
    form->addRow(tr("Mode:"), m_mode);
    form->addRow(tr("Monitor:"), m_monitor);
    auto* delayRow = new QHBoxLayout;
    delayRow->addWidget(m_delay);
    delayRow->addWidget(m_delayToggle);
    delayRow->addStretch();
    form->addRow(tr("Delay before capture:"), delayRow);
    form->addRow(tr("Auto-snap after region:"), m_autocapture);
    form->addRow(QString(), m_preview);
    form->addRow(QString(), m_clipboard);
    form->addRow(QString(), m_save);
    form->addRow(tr("Folder:"), saveRow);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(m_capture);

    auto* editLast = new QPushButton(tr("Edit last capture"), this);
    editLast->setObjectName(QStringLiteral("editLastButton"));
    editLast->setToolTip(tr("Open the editor with the last capture from the history"));
    connect(editLast, &QPushButton::clicked, this, [this] {
        if (PreviewWindow::latestHistoryImage().isEmpty()) {
            QMessageBox::information(this, tr("Fireshot"), tr("No captures yet."));
            return;
        }
        QProcess::startDetached(QCoreApplication::applicationFilePath(),
                                { QStringLiteral("editor") });
        close();
    });
    layout->addWidget(editLast);

    m_monitor->setEnabled(false);
    m_autocapture->setEnabled(true);
    refreshMonitors();
}

CaptureOptions CaptureWindow::optionsFromUi() const
{
    CaptureOptions options;
    options.mode = CaptureMode(m_mode->currentData().toInt());
    options.screenIndex = m_monitor->currentData().toInt();
    options.delayMilliseconds = m_delay->value() * 1000;
    options.autocaptureMilliseconds = m_autocapture->value() * 1000;
    options.clipboard = m_clipboard->isChecked();
    options.preview = m_preview->isChecked();
    options.savePath = m_save->isChecked() ? m_path->text() : QString();
    return options;
}

void CaptureWindow::onCaptureClicked()
{
    const CaptureOptions options = optionsFromUi();

    if (options.mode != CaptureMode::Gui && !options.preview && !options.clipboard
        && options.savePath.isEmpty()) {
        QMessageBox::warning(this,
                             tr("Fireshot"),
                             tr("Full-screen and monitor captures need an output: "
                                "pick \"Show preview\", \"Copy to clipboard\" or "
                                "\"Save to folder\"."));
        return;
    }

    // The launcher itself must not be in the capture; the session hides the
    // countdown badge before grabbing as well.
    hide();

    auto* session = new CaptureSession(options, this);
    connect(session, &CaptureSession::done, this, &CaptureWindow::onCaptureDone);
    session->start();
}

void CaptureWindow::onCaptureDone(int exitCode)
{
    if (exitCode == CaptureSession::ExitFailure) {
        QMessageBox::warning(this,
                             tr("Fireshot"),
                             tr("The capture failed. Launched from a terminal, the reason is "
                                "printed there; menu launches log it to the session journal."));
    }
    // The capture is finished: close the launcher so the application exits
    // fully. Showing the window again would leave it on screen, where the
    // next capture could include it.
    close();
}

void CaptureWindow::refreshMonitors()
{
    const QSignalBlocker blocker(m_monitor);
    m_monitor->clear();
    m_monitor->addItem(tr("Monitor under the pointer"), -1);

    const QList<QScreen*> screens = QGuiApplication::screens();
    QScreen* pointedAt = QGuiApplication::screenAt(QCursor::pos());
    int currentIndex = 0;
    for (int i = 0; i < screens.size(); ++i) {
        const QRect geometry = screens[i]->geometry();
        m_monitor->addItem(tr("Monitor %1: %2 (%3 x %4)")
                             .arg(i + 1)
                             .arg(screens[i]->name())
                             .arg(geometry.width())
                             .arg(geometry.height()),
                           i);
        if (screens[i] == pointedAt) {
            currentIndex = m_monitor->count() - 1;
        }
    }
    m_monitor->setCurrentIndex(currentIndex);
}

void CaptureWindow::showEvent(QShowEvent* event)
{
    QDialog::showEvent(event);
    refreshMonitors();
    // Centre on the pointer's screen once the size is settled.
    QTimer::singleShot(0, this, [this] {
        QScreen* screen = QGuiApplication::screenAt(QCursor::pos());
        if (!screen) {
            screen = QGuiApplication::primaryScreen();
        }
        if (screen) {
            const QRect available = screen->availableGeometry();
            move(available.center() - QRect(QPoint(0, 0), size()).center());
        }
    });
}
