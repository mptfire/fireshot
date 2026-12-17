#ifndef FIRESHOT_PREVIEWWINDOW_H
#define FIRESHOT_PREVIEWWINDOW_H

#include <QColor>
#include <QDialog>
#include <QImage>
#include <QList>

#include <functional>

class QCheckBox;
class QKeyEvent;
class QLabel;
class QListWidget;
class QTimer;
class QToolButton;

class CanvasView;

// Post-capture editor. Light theme by default; a Dark theme tick box switches.
// Annotation tools: arrow, line, rectangle, ellipse, pencil, marker, text,
// pixelate, solid redact. Colour swatches, size, undo/redo, history strip.
class PreviewWindow : public QDialog
{
    Q_OBJECT
public:
    enum class Tool { None, Arrow, Line, Rectangle, Ellipse, Pencil, Marker, Text, Pixelate, Redact };

    explicit PreviewWindow(const QImage& image,
                           QWidget* parent = nullptr,
                           bool recordHistory = true);

    QImage renderedImage() const;

    static QString latestHistoryImage();
    static QString historyDirectory();

    // Shared Copy / Save wiring used by both CaptureSession and `fireshot editor`.
    // Respects saveTargetDir (falling back to Output::defaultDirectory() when empty),
    // reports errors in the editor status bar, and invokes logFn (if provided).
    void wireDefaultActions(const QString& saveTargetDir = QString(),
                            std::function<void(const QString&)> logFn = {});

    void showStatus(const QString& message);
    void confirmAndClose(const QString& message, int milliseconds = 700);
    bool autoCloseOnAction() const;

signals:
    void copyRequested(const QImage& image);
    void saveRequested(const QImage& image);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void reject() override;

private:
    void setTool(Tool tool);
    void setColor(const QColor& color);
    void setColorChecked(const QColor& color);
    void stepThickness(int direction);
    void applyTheme(bool dark);
    void onHistoryClicked(int row);
    void saveToHistory(const QImage& image);
    void replaceHistoryWithRedacted(const QImage& annotated);
    void clearHistory();
    void refreshHistory();
    static void hardenExistingHistoryFiles(const QString& dirPath);

    CanvasView* m_canvas = nullptr;
    QListWidget* m_history = nullptr;
    QList<QToolButton*> m_toolButtons;
    QList<Tool> m_toolOrder;
    QList<QToolButton*> m_colorButtons;
    QLabel* m_sizeLabel = nullptr;
    QLabel* m_status = nullptr;
    QCheckBox* m_autoClose = nullptr;
    QCheckBox* m_themeToggle = nullptr;
    QTimer* m_closeTimer = nullptr;
    QString m_sessionHistoryPath;
    bool m_actionCompleted = false;
    int m_thicknessIndex = 1;
};

#endif
