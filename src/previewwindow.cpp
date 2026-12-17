#include "previewwindow.h"

#include <QBuffer>
#include <QColor>
#include <QCursor>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QKeyEvent>
#include <QKeySequence>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QStandardPaths>
#include <QToolButton>
#include <QVBoxLayout>

#include <functional>

#include <cmath>

namespace {
constexpr int DefaultHistory = 30;
// History entries are capped at 250 KB: PNG when it fits, otherwise JPEG
// (quality lowered, then the image scaled down) until it fits.
constexpr qint64 HistoryMaxBytes = 250 * 1024;
const QColor AnnotationColor(255, 106, 61);

QString historyDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
           + QStringLiteral("/history");
}

// Writes image into dir under base, never larger than HistoryMaxBytes.
// Returns the path written, or an empty string on failure.
QString saveHistoryImage(const QImage& image, const QDir& dir, const QString& base)
{
    auto writeBytes = [&dir, &base](const QByteArray& bytes, const char* extension) {
        const QString path = dir.filePath(base + QLatin1Char('.') + QLatin1String(extension));
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) {
            return QString();
        }
        return path;
    };

    QByteArray png;
    QBuffer pngBuffer(&png);
    pngBuffer.open(QIODevice::WriteOnly);
    image.save(&pngBuffer, "PNG");
    pngBuffer.close();
    if (png.size() <= HistoryMaxBytes) {
        return writeBytes(png, "png");
    }

    QImage work = image;
    for (int round = 0; round < 6; ++round) {
        for (int quality = 90; quality >= 40; quality -= 10) {
            QByteArray jpeg;
            QBuffer buffer(&jpeg);
            buffer.open(QIODevice::WriteOnly);
            work.save(&buffer, "JPEG", quality);
            buffer.close();
            if (jpeg.size() <= HistoryMaxBytes) {
                return writeBytes(jpeg, "jpg");
            }
        }
        work = work.scaled(work.size() * 3 / 4, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    // Still over the cap after shrinking: store the smallest attempt anyway so
    // the history entry is not lost.
    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    work.save(&buffer, "JPEG", 40);
    buffer.close();
    return writeBytes(jpeg, "jpg");
}

QRectF fitRect(const QSize& imageSize, const QSize& widgetSize)
{
    if (imageSize.isEmpty() || widgetSize.isEmpty()) {
        return QRectF();
    }
    const qreal scale = qMin(qreal(widgetSize.width()) / imageSize.width(),
                             qreal(widgetSize.height()) / imageSize.height());
    const QSizeF fitted(imageSize.width() * scale, imageSize.height() * scale);
    return QRectF((widgetSize.width() - fitted.width()) / 2.0,
                  (widgetSize.height() - fitted.height()) / 2.0,
                  fitted.width(),
                  fitted.height());
}

qreal penWidthFor(const QImage& image)
{
    return qMax<qreal>(2.0, image.width() / 400.0);
}

struct Shape
{
    PreviewWindow::Tool kind = PreviewWindow::Tool::None;
    QPointF a;
    QPointF b;
    QString text;
};

void paintShape(QPainter& painter, const Shape& shape, const QImage& image)
{
    const qreal penWidth = penWidthFor(image);
    painter.setPen(QPen(AnnotationColor, penWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    switch (shape.kind) {
    case PreviewWindow::Tool::Rectangle:
        painter.drawRect(QRectF(shape.a, shape.b).normalized());
        break;
    case PreviewWindow::Tool::Arrow: {
        painter.drawLine(shape.a, shape.b);
        const QLineF line(shape.a, shape.b);
        if (line.length() > 0.5) {
            const qreal head = qMax<qreal>(6.0, 6.0 * penWidth);
            const qreal angle = std::atan2(-line.dy(), line.dx());
            const qreal spread = 0.45;
            const QPointF left =
              shape.b - QPointF(std::cos(angle - spread), -std::sin(angle - spread)) * head;
            const QPointF right =
              shape.b - QPointF(std::cos(angle + spread), -std::sin(angle + spread)) * head;
            painter.drawLine(shape.b, left);
            painter.drawLine(shape.b, right);
        }
        break;
    }
    case PreviewWindow::Tool::Text: {
        QFont font = painter.font();
        font.setPixelSize(qMax(12, int(image.height() / 22)));
        font.setBold(true);
        painter.setFont(font);
        painter.drawText(shape.a, shape.text);
        break;
    }
    case PreviewWindow::Tool::None:
        break;
    }
}
} // namespace

// The drawing surface: scaled capture plus the annotation shapes.
class CanvasView : public QWidget
{
public:
    explicit CanvasView(QWidget* parent = nullptr)
      : QWidget(parent)
    {
        setObjectName(QStringLiteral("canvas"));
        setMinimumSize(480, 320);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setImage(const QImage& image)
    {
        m_image = image;
        update();
    }

    const QImage& image() const { return m_image; }

    void setTool(PreviewWindow::Tool tool)
    {
        m_tool = tool;
        setCursor(tool == PreviewWindow::Tool::None ? Qt::ArrowCursor : Qt::CrossCursor);
    }

    void undo()
    {
        if (!m_shapes.isEmpty()) {
            m_shapes.removeLast();
            update();
        }
    }

    bool hasShapes() const { return !m_shapes.isEmpty(); }

    std::function<QString(const QPoint&)> textPrompt;

    QImage rendered() const
    {
        QImage result = m_image;
        if (result.isNull()) {
            return result;
        }
        result.setDevicePixelRatio(1.0);
        QPainter painter(&result);
        painter.setRenderHint(QPainter::Antialiasing);
        for (const Shape& shape : m_shapes) {
            paintShape(painter, shape, m_image);
        }
        return result;
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        if (m_image.isNull()) {
            return;
        }
        const QRectF target = fitRect(m_image.size(), size());
        painter.drawImage(target, m_image);

        // Shapes are stored in image coordinates; paint them scaled.
        const qreal scale = target.width() / m_image.width();
        painter.save();
        painter.translate(target.topLeft());
        painter.scale(scale, scale);
        for (const Shape& shape : m_shapes) {
            paintShape(painter, shape, m_image);
        }
        if (m_drawing) {
            paintShape(painter, m_draft, m_image);
        }
        painter.restore();
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (m_tool == PreviewWindow::Tool::None || m_image.isNull()
            || event->button() != Qt::LeftButton) {
            QWidget::mousePressEvent(event);
            return;
        }
        const QPointF point = toImage(event->position());
        if (!fitRect(m_image.size(), size()).contains(event->position())) {
            QWidget::mousePressEvent(event);
            return;
        }
        m_draft = Shape{ m_tool, point, point, QString() };
        m_drawing = true;
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        if (m_drawing) {
            m_draft.b = toImage(event->position());
            update();
        }
    }

    void mouseReleaseEvent(QMouseEvent* event) override
    {
        if (!m_drawing) {
            return;
        }
        m_drawing = false;
        m_draft.b = toImage(event->position());

        if (m_tool == PreviewWindow::Tool::Text) {
            if (textPrompt) {
                const QString text = textPrompt(QPoint());
                if (!text.isEmpty()) {
                    m_draft.text = text;
                    m_shapes.append(m_draft);
                }
            }
        } else if ((m_draft.b - m_draft.a).manhattanLength() > 4) {
            m_shapes.append(m_draft);
        }
        update();
    }

private:
    QPointF toImage(const QPointF& widgetPoint) const
    {
        const QRectF target = fitRect(m_image.size(), size());
        const qreal scale = target.width() / m_image.width();
        return QPointF(qBound<qreal>(0, (widgetPoint.x() - target.left()) / scale, m_image.width()),
                       qBound<qreal>(0, (widgetPoint.y() - target.top()) / scale, m_image.height()));
    }

    QImage m_image;
    QVector<Shape> m_shapes;
    Shape m_draft;
    bool m_drawing = false;
    PreviewWindow::Tool m_tool = PreviewWindow::Tool::None;
};

PreviewWindow::PreviewWindow(const QImage& image, QWidget* parent)
  : QDialog(parent)
{
    setWindowTitle(tr("Fireshot — editor"));
    resize(900, 680);

    m_canvas = new CanvasView(this);
    m_canvas->setImage(image);
    m_canvas->textPrompt = [this](const QPoint&) {
        return QInputDialog::getText(this, tr("Add text"), tr("Text:"));
    };

    auto* arrowButton = new QToolButton(this);
    arrowButton->setObjectName(QStringLiteral("arrowButton"));
    arrowButton->setText(tr("Arrow"));
    arrowButton->setCheckable(true);
    connect(arrowButton, &QToolButton::clicked, this, [this, arrowButton] {
        setTool(arrowButton->isChecked() ? Tool::Arrow : Tool::None);
    });

    auto* rectButton = new QToolButton(this);
    rectButton->setObjectName(QStringLiteral("rectButton"));
    rectButton->setText(tr("Rectangle"));
    rectButton->setCheckable(true);
    connect(rectButton, &QToolButton::clicked, this, [this, rectButton] {
        setTool(rectButton->isChecked() ? Tool::Rectangle : Tool::None);
    });

    auto* textButton = new QToolButton(this);
    textButton->setObjectName(QStringLiteral("textButton"));
    textButton->setText(tr("Text"));
    textButton->setCheckable(true);
    connect(textButton, &QToolButton::clicked, this, [this, textButton] {
        setTool(textButton->isChecked() ? Tool::Text : Tool::None);
    });

    m_toolButtons = { arrowButton, rectButton, textButton };

    auto* undoButton = new QToolButton(this);
    undoButton->setObjectName(QStringLiteral("undoButton"));
    undoButton->setText(tr("Undo"));
    connect(undoButton, &QToolButton::clicked, this, [this] {
        m_canvas->undo();
    });

    auto* copyButton = new QPushButton(tr("Copy"), this);
    copyButton->setObjectName(QStringLiteral("copyButton"));
    copyButton->setDefault(true);
    copyButton->setToolTip(tr("Copy to clipboard (Ctrl+C)"));
    connect(copyButton, &QPushButton::clicked, this, [this] { emit copyRequested(renderedImage()); });

    auto* saveButton = new QPushButton(tr("Save"), this);
    saveButton->setObjectName(QStringLiteral("saveButton"));
    saveButton->setToolTip(tr("Save to the pictures folder (Ctrl+S)"));
    connect(saveButton, &QPushButton::clicked, this, [this] { emit saveRequested(renderedImage()); });

    auto* closeButton = new QPushButton(tr("Close"), this);
    closeButton->setObjectName(QStringLiteral("closeButton"));
    closeButton->setToolTip(tr("Discard (Escape)"));
    connect(closeButton, &QPushButton::clicked, this, &QDialog::reject);

    auto* tools = new QHBoxLayout;
    tools->addWidget(arrowButton);
    tools->addWidget(rectButton);
    tools->addWidget(textButton);
    tools->addWidget(undoButton);
    tools->addStretch();
    tools->addWidget(closeButton);
    tools->addWidget(saveButton);
    tools->addWidget(copyButton);

    m_history = new QListWidget(this);
    m_history->setObjectName(QStringLiteral("historyList"));
    m_history->setViewMode(QListView::IconMode);
    m_history->setFlow(QListView::LeftToRight);
    m_history->setIconSize(QSize(96, 64));
    m_history->setFixedHeight(104);
    m_history->setSpacing(4);
    m_history->setMovement(QListView::Static);
    m_history->setWrapping(false);
    connect(m_history, &QListWidget::currentRowChanged, this, &PreviewWindow::onHistoryClicked);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(tools);
    layout->addWidget(m_canvas, 1);
    layout->addWidget(m_history);

    saveToHistory(image);
    refreshHistory();
}

QImage PreviewWindow::renderedImage() const
{
    return m_canvas->rendered();
}

void PreviewWindow::setTool(Tool tool)
{
    m_canvas->setTool(tool);
    static const QVector<Tool> tools = { Tool::Arrow, Tool::Rectangle, Tool::Text };
    for (int i = 0; i < m_toolButtons.size() && i < tools.size(); ++i) {
        // Clicking the active tool again turns it off.
        const bool active = tools.at(i) == tool;
        m_toolButtons.at(i)->setChecked(active);
    }
}

void PreviewWindow::saveToHistory(const QImage& image)
{
    QDir dir(historyDir());
    if (!dir.mkpath(QStringLiteral("."))) {
        return;
    }
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss-zzz"));
    if (saveHistoryImage(image, dir, QStringLiteral("fireshot_%1").arg(stamp)).isEmpty()) {
        return;
    }

    // Keep the newest captures only.
    const QFileInfoList files = dir.entryInfoList(
      { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") },
      QDir::Files,
      QDir::Time);
    for (int i = DefaultHistory; i < files.size(); ++i) {
        QFile::remove(files.at(i).absoluteFilePath());
    }
}

void PreviewWindow::refreshHistory()
{
    m_history->blockSignals(true);
    m_history->clear();
    const QDir dir(historyDir());
    const QFileInfoList files = dir.entryInfoList(
      { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") },
      QDir::Files,
      QDir::Time);
    for (const QFileInfo& info : files) {
        const QImage thumb(info.absoluteFilePath());
        if (thumb.isNull()) {
            continue;
        }
        auto* item = new QListWidgetItem(QIcon(QPixmap::fromImage(thumb)), QString());
        item->setData(Qt::UserRole, info.absoluteFilePath());
        item->setToolTip(info.fileName());
        m_history->addItem(item);
    }
    m_history->blockSignals(false);
}

void PreviewWindow::onHistoryClicked(int row)
{
    if (row < 0) {
        return;
    }
    const QString path = m_history->item(row)->data(Qt::UserRole).toString();
    const QImage image(path);
    if (!image.isNull()) {
        m_canvas->setImage(image);
    }
}

void PreviewWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->matches(QKeySequence::Copy)) {
        emit copyRequested(renderedImage());
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::Save)) {
        emit saveRequested(renderedImage());
        event->accept();
        return;
    }
    if (event->matches(QKeySequence::Undo)) {
        m_canvas->undo();
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event); // Escape rejects via QDialog
}
