#ifndef FIRESHOT_PREVIEWWINDOW_H
#define FIRESHOT_PREVIEWWINDOW_H

#include <QDialog>
#include <QImage>

class QKeyEvent;

// Post-capture preview: shows the captured image and offers Copy, Save and
// Close. Copy hands the image to the clipboard and closes; Save writes to the
// default pictures folder under an automatic name; Escape or the window close
// button rejects the dialog (the session treats that as "discard").
class PreviewWindow : public QDialog
{
    Q_OBJECT
public:
    explicit PreviewWindow(const QImage& image, QWidget* parent = nullptr);

signals:
    void copyRequested();
    void saveRequested();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    QImage m_image;
};

#endif
