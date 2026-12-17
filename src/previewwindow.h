#ifndef FIRESHOT_PREVIEWWINDOW_H
#define FIRESHOT_PREVIEWWINDOW_H

#include <QDialog>
#include <QImage>

#include <functional>

class QKeyEvent;
class QListWidget;
class QPushButton;
class QToolButton;

// Canvas widget inside the preview window. Declared here so PreviewWindow
// can hold the pointer; defined in previewwindow.cpp.
class CanvasView;

// Post-capture editor: shows the capture on a canvas with a small annotation
// toolbar (arrow, rectangle, text, undo) and a strip of previous captures
// along the bottom that can be clicked to reopen. Copy hands the annotated
// image to the clipboard and closes; Save writes it to the pictures folder;
// Escape or the window close button rejects the dialog (discard).
class PreviewWindow : public QDialog
{
    Q_OBJECT
public:
    enum class Tool { None, Arrow, Rectangle, Text };

    explicit PreviewWindow(const QImage& image, QWidget* parent = nullptr);

    // Current image with all annotations drawn onto it.
    QImage renderedImage() const;

signals:
    void copyRequested(const QImage& image);
    void saveRequested(const QImage& image);

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    void setTool(Tool tool);
    void onHistoryClicked(int row);
    void saveToHistory(const QImage& image);
    void refreshHistory();

    CanvasView* m_canvas = nullptr;
    QListWidget* m_history = nullptr;
    QList<QToolButton*> m_toolButtons;
};

#endif
