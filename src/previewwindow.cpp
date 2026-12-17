#include "previewwindow.h"

#include <QCursor>
#include <QDir>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QScreen>
#include <QVBoxLayout>

PreviewWindow::PreviewWindow(const QImage& image, QWidget* parent)
  : QDialog(parent)
  , m_image(image)
{
    setWindowTitle(tr("Fireshot — preview"));

    auto* picture = new QLabel(this);
    picture->setAlignment(Qt::AlignCenter);

    // Fit large captures on the screen; small ones stay at their size.
    QScreen* screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) {
        screen = QGuiApplication::primaryScreen();
    }
    QSize maxSize(900, 600);
    if (screen) {
        maxSize = screen->availableGeometry().size() * 0.7;
    }
    QPixmap pixmap = QPixmap::fromImage(image);
    if (pixmap.width() > maxSize.width() || pixmap.height() > maxSize.height()) {
        pixmap = pixmap.scaled(maxSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    picture->setPixmap(pixmap);

    auto* copyButton = new QPushButton(tr("Copy"), this);
    copyButton->setObjectName(QStringLiteral("copyButton"));
    copyButton->setDefault(true);
    copyButton->setToolTip(tr("Copy to clipboard (Ctrl+C)"));
    connect(copyButton, &QPushButton::clicked, this, &PreviewWindow::copyRequested);

    auto* saveButton = new QPushButton(tr("Save"), this);
    saveButton->setObjectName(QStringLiteral("saveButton"));
    saveButton->setToolTip(tr("Save to %1 (Ctrl+S)").arg(QDir::homePath() + QStringLiteral("/Pictures")));
    connect(saveButton, &QPushButton::clicked, this, &PreviewWindow::saveRequested);

    auto* closeButton = new QPushButton(tr("Close"), this);
    closeButton->setObjectName(QStringLiteral("closeButton"));
    closeButton->setToolTip(tr("Discard (Escape)"));
    connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(closeButton);
    buttons->addWidget(saveButton);
    buttons->addWidget(copyButton);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(picture, 1);
    layout->addLayout(buttons);

    resize(pixmap.size() + QSize(40, 80));
}

void PreviewWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->matches(QKeySequence::Copy)) {
        emit copyRequested();
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::Save)) {
        emit saveRequested();
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event); // Escape rejects via QDialog
}
