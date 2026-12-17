#ifndef FIRESHOT_PREVIEWWINDOW_H
#define FIRESHOT_PREVIEWWINDOW_H

#include <QColor>
#include <QDialog>
#include <QImage>
#include <QList>

class QCheckBox;
class QKeyEvent;
class QLabel;
class QListWidget;
class QToolButton;

class CanvasView;

// Post-capture editor: canvas with annotation tools (arrow, line, rectangle,
// ellipse, pencil, marker, text, pixelate), colour swatches, thickness
// control and undo/redo; a strip of previous captures along the bottom that
// can be clicked to reopen. Copy hands the annotated image to the clipboard
// and closes; Save writes it to the pictures folder; Escape or the close
// button rejects the dialog (discard).
class PreviewWindow : public QDialog
{
    Q_OBJECT
public:
    enum class Tool { None, Arrow, Line, Rectangle, Ellipse, Pencil, Marker, Text, Pixelate };

    explicit PreviewWindow(const QImage& image, QWidget* parent = nullptr);

    // Current image with all annotations drawn onto it.
    QImage renderedImage() const;

    // Path of the newest capture in the history, or an empty string.
    static QString latestHistoryImage();
    // Directory that holds the capture history.
    static QString historyDirectory();

    // Shows a short confirmation text in the footer. When "Close after
    // Copy/Save" is ticked (the default) the dialog also closes after the
    // given time; when it is unticked the dialog stays open.
    void confirmAndClose(const QString& message, int milliseconds = 700);
    // True when the "Close after Copy/Save" box is ticked.
    bool autoCloseOnAction() const;

signals:
    void copyRequested(const QImage& image);
    void saveRequested(const QImage& image);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    void setTool(Tool tool);
    void setColor(const QColor& color);
    void setColorChecked(const QColor& color);
    void stepThickness(int direction);
    void applyTheme(bool dark);
    void onHistoryClicked(int row);
    void saveToHistory(const QImage& image);
    void refreshHistory();

    CanvasView* m_canvas = nullptr;
    QListWidget* m_history = nullptr;
    QList<QToolButton*> m_toolButtons;
    QList<Tool> m_toolOrder;
    QList<QToolButton*> m_colorButtons;
    QLabel* m_sizeLabel = nullptr;
    QLabel* m_status = nullptr;
    QCheckBox* m_autoClose = nullptr;
    QCheckBox* m_themeToggle = nullptr;
    int m_thicknessIndex = 1;
};

#endif
