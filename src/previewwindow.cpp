#include "previewwindow.h"

#include <QBuffer>
#include <QCheckBox>
#include <QColor>
#include <QCoreApplication>
#include <QCursor>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QImageReader>
#include <QInputDialog>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineF>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QProcess>
#include <QPushButton>
#include <QScreen>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>
#include <functional>

namespace {
constexpr int DefaultHistory = 30;
// History entries are capped at 250 KB: PNG when it fits, otherwise JPEG
// (quality lowered, then the image scaled down) until it fits.
constexpr qint64 HistoryMaxBytes = 250 * 1024;
// Thickness multipliers, smallest first.
constexpr qreal ThicknessSteps[] = { 0.5, 1.0, 1.5, 2.0, 3.0, 4.0 };
constexpr int ThicknessStepCount = int(sizeof(ThicknessSteps) / sizeof(ThicknessSteps[0]));

struct Swatch
{
    const char* objectName;
    QRgb rgb;
};

constexpr Swatch Swatches[] = {
    { "colorAccent", 0xFFFF6A3D }, { "colorRed", 0xFFE5484D },  { "colorYellow", 0xFFFFD60A },
    { "colorGreen", 0xFF30A46C },  { "colorBlue", 0xFF3E63DD }, { "colorWhite", 0xFFFFFFFF },
    { "colorBlack", 0xFF111111 },
};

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
        file.close();
        // Captures may hold private screen content: owner read/write only.
        QFile::setPermissions(path, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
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

qreal basePenWidth(const QImage& image)
{
    return qMax<qreal>(2.0, image.width() / 400.0);
}

struct Shape
{
    PreviewWindow::Tool kind = PreviewWindow::Tool::None;
    QVector<QPointF> points;
    QString text;
    QColor color = Qt::white;
    qreal width = 4.0;
};

bool isFreehand(PreviewWindow::Tool tool)
{
    return tool == PreviewWindow::Tool::Pencil || tool == PreviewWindow::Tool::Marker;
}

void paintShape(QPainter& painter, const Shape& shape, const QImage& image)
{
    if (shape.points.isEmpty()) {
        return;
    }
    const QPointF first = shape.points.first();
    const QPointF last = shape.points.last();

    if (shape.kind == PreviewWindow::Tool::Text) {
        QFont font = painter.font();
        font.setPixelSize(qMax(12, int(image.height() / 22)));
        font.setBold(true);
        painter.setFont(font);
        painter.setPen(shape.color);
        painter.drawText(first, shape.text);
        return;
    }

    if (shape.kind == PreviewWindow::Tool::Pixelate) {
        const QRect area = QRectF(first, last).normalized().toRect().intersected(image.rect());
        if (area.isEmpty()) {
            return;
        }
        const int block = qMax(6, image.width() / 120);
        const QImage small = image.copy(area).scaled(qMax(1, area.width() / block),
                                                     qMax(1, area.height() / block),
                                                     Qt::IgnoreAspectRatio,
                                                     Qt::FastTransformation);
        painter.drawImage(area.topLeft(), small.scaled(area.size(), Qt::IgnoreAspectRatio, Qt::FastTransformation));
        return;
    }

    QColor penColor = shape.color;
    qreal penWidth = shape.width;
    if (shape.kind == PreviewWindow::Tool::Marker) {
        penColor.setAlpha(110);
        penWidth = shape.width * 2.5;
    }
    painter.setPen(QPen(penColor, penWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);

    switch (shape.kind) {
    case PreviewWindow::Tool::Line:
        painter.drawLine(first, last);
        break;
    case PreviewWindow::Tool::Arrow: {
        painter.drawLine(first, last);
        const QLineF line(first, last);
        if (line.length() > 0.5) {
            const qreal head = qMax<qreal>(6.0, 6.0 * penWidth);
            const qreal angle = std::atan2(-line.dy(), line.dx());
            const qreal spread = 0.45;
            const QPointF left =
              last - QPointF(std::cos(angle - spread), -std::sin(angle - spread)) * head;
            const QPointF right =
              last - QPointF(std::cos(angle + spread), -std::sin(angle + spread)) * head;
            painter.drawLine(last, left);
            painter.drawLine(last, right);
        }
        break;
    }
    case PreviewWindow::Tool::Rectangle:
        painter.drawRect(QRectF(first, last).normalized());
        break;
    case PreviewWindow::Tool::Ellipse:
        painter.drawEllipse(QRectF(first, last).normalized());
        break;
    case PreviewWindow::Tool::Pencil:
    case PreviewWindow::Tool::Marker:
        if (shape.points.size() >= 2) {
            painter.drawPolyline(QPolygonF(shape.points));
        }
        break;
    default:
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
        m_shapes.clear();
        m_redo.clear();
        update();
    }

    const QImage& image() const { return m_image; }

    void setTool(PreviewWindow::Tool tool)
    {
        m_tool = tool;
        setCursor(tool == PreviewWindow::Tool::None ? Qt::ArrowCursor : Qt::CrossCursor);
    }

    void setColor(const QColor& color) { m_color = color; }

    void setThicknessIndex(int index)
    {
        m_thicknessIndex = qBound(0, index, ThicknessStepCount - 1);
    }

    void undo()
    {
        if (!m_shapes.isEmpty()) {
            m_redo.append(m_shapes.takeLast());
            update();
        }
    }

    void redo()
    {
        if (!m_redo.isEmpty()) {
            m_shapes.append(m_redo.takeLast());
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
        // Scaling a large capture on every repaint is expensive; cache the
        // scaled pixmap for the current size and image.
        const QSize targetSize = target.size().toSize();
        if (m_scaled.isNull() || m_scaledSize != targetSize || m_scaledKey != m_image.cacheKey()) {
            m_scaled = QPixmap::fromImage(
              m_image.scaled(targetSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            m_scaledSize = targetSize;
            m_scaledKey = m_image.cacheKey();
        }
        painter.drawPixmap(target.topLeft(), m_scaled);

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

        // Firm border around the image area so the capture is clearly
        // distinguished from the editor background.
        painter.setPen(QPen(QColor(255, 106, 61), 2));
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(target.adjusted(-1, -1, 1, 1));
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        if (m_tool == PreviewWindow::Tool::None || m_image.isNull()
            || event->button() != Qt::LeftButton) {
            QWidget::mousePressEvent(event);
            return;
        }
        if (!fitRect(m_image.size(), size()).contains(event->position())) {
            QWidget::mousePressEvent(event);
            return;
        }
        m_draft = Shape{};
        m_draft.kind = m_tool;
        m_draft.points = { toImage(event->position()) };
        m_draft.color = m_color;
        m_draft.width = basePenWidth(m_image) * ThicknessSteps[m_thicknessIndex];
        m_drawing = true;
        update();
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        if (!m_drawing) {
            return;
        }
        const QPointF point = toImage(event->position());
        if (isFreehand(m_tool)) {
            if ((point - m_draft.points.last()).manhattanLength() >= 1.5) {
                m_draft.points.append(point);
                update();
            }
        } else if (m_draft.points.size() == 1) {
            m_draft.points.append(point);
            update();
        } else {
            m_draft.points[1] = point;
            update();
        }
    }

    void mouseReleaseEvent(QMouseEvent* event) override
    {
        if (!m_drawing) {
            return;
        }
        m_drawing = false;
        const QPointF point = toImage(event->position());
        if (isFreehand(m_tool)) {
            m_draft.points.append(point);
        } else if (m_draft.points.size() == 1) {
            m_draft.points.append(point);
        } else {
            m_draft.points[1] = point;
        }

        if (m_tool == PreviewWindow::Tool::Text) {
            if (textPrompt) {
                const QString text = textPrompt(QPoint());
                if (!text.isEmpty()) {
                    m_draft.text = text;
                    commit(m_draft);
                }
            }
        } else if (isFreehand(m_tool)) {
            if (m_draft.points.size() >= 2) {
                commit(m_draft);
            }
        } else if ((m_draft.points.last() - m_draft.points.first()).manhattanLength() > 4) {
            commit(m_draft);
        }
        update();
    }

private:
    void commit(const Shape& shape)
    {
        m_shapes.append(shape);
        m_redo.clear();
    }

    QPointF toImage(const QPointF& widgetPoint) const
    {
        const QRectF target = fitRect(m_image.size(), size());
        const qreal scale = target.width() / m_image.width();
        return QPointF(qBound<qreal>(0, (widgetPoint.x() - target.left()) / scale, m_image.width()),
                       qBound<qreal>(0, (widgetPoint.y() - target.top()) / scale, m_image.height()));
    }

    QImage m_image;
    QPixmap m_scaled;        // cached scaled copy of m_image for the canvas size
    QSize m_scaledSize;
    qint64 m_scaledKey = -1;
    QVector<Shape> m_shapes;
    QVector<Shape> m_redo;
    Shape m_draft;
    bool m_drawing = false;
    PreviewWindow::Tool m_tool = PreviewWindow::Tool::None;
    QColor m_color = QColor(255, 106, 61);
    int m_thicknessIndex = 1;
};

PreviewWindow::PreviewWindow(const QImage& image, QWidget* parent)
  : QDialog(parent)
{
    setWindowTitle(tr("Fireshot — editor"));
    // Fixed size: the editor window stays the same for every capture size;
    // the image is scaled to fit inside the canvas.
    setFixedSize(1100, 760);

    // Light theme is the default; the Dark theme tick box switches at runtime.
    applyTheme(false);

    m_canvas = new CanvasView(this);
    m_canvas->setImage(image);
    m_canvas->textPrompt = [this](const QPoint&) {
        return QInputDialog::getText(this, tr("Add text"), tr("Text:"));
    };

    struct ToolDef
    {
        Tool tool;
        const char* objectName;
        const char* label;
    };
    const ToolDef toolDefs[] = {
        { Tool::Arrow, "arrowButton", "Arrow" },       { Tool::Line, "lineButton", "Line" },
        { Tool::Rectangle, "rectButton", "Rectangle" },{ Tool::Ellipse, "ellipseButton", "Ellipse" },
        { Tool::Pencil, "pencilButton", "Pencil" },    { Tool::Marker, "markerButton", "Marker" },
        { Tool::Text, "textButton", "Text" },          { Tool::Pixelate, "pixelateButton", "Pixelate" },
    };

    auto* toolsRow = new QHBoxLayout;
    for (const ToolDef& def : toolDefs) {
        auto* button = new QToolButton(this);
        button->setObjectName(QString::fromLatin1(def.objectName));
        button->setText(tr(def.label));
        button->setCheckable(true);
        const Tool tool = def.tool;
        connect(button, &QToolButton::clicked, this, [this, button, tool] {
            setTool(button->isChecked() ? tool : Tool::None);
        });
        m_toolButtons.append(button);
        m_toolOrder.append(tool);
        toolsRow->addWidget(button);
    }
    toolsRow->addSpacing(8);

    auto* undoButton = new QToolButton(this);
    undoButton->setObjectName(QStringLiteral("undoButton"));
    undoButton->setText(tr("Undo"));
    connect(undoButton, &QToolButton::clicked, this, [this] { m_canvas->undo(); });
    toolsRow->addWidget(undoButton);

    auto* redoButton = new QToolButton(this);
    redoButton->setObjectName(QStringLiteral("redoButton"));
    redoButton->setText(tr("Redo"));
    connect(redoButton, &QToolButton::clicked, this, [this] { m_canvas->redo(); });
    toolsRow->addWidget(redoButton);

    toolsRow->addStretch();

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

    // Back to the capture start screen (the launcher window).
    auto* captureButton = new QPushButton(tr("Capture"), this);
    captureButton->setObjectName(QStringLiteral("captureButton"));
    captureButton->setToolTip(tr("Close the editor and open the capture window"));
    connect(captureButton, &QPushButton::clicked, this, [this] {
        QProcess::startDetached(QCoreApplication::applicationFilePath(),
                                { QStringLiteral("launcher") });
        reject();
    });

    toolsRow->addWidget(copyButton);
    toolsRow->addWidget(saveButton);
    toolsRow->addWidget(closeButton);
    toolsRow->addWidget(captureButton);

    // Options row: colour swatches + thickness.
    auto* optionsRow = new QHBoxLayout;
    optionsRow->addWidget(new QLabel(tr("Colour:"), this));
    for (const Swatch& swatch : Swatches) {
        auto* button = new QToolButton(this);
        button->setObjectName(QString::fromLatin1(swatch.objectName));
        button->setCheckable(true);
        button->setFixedSize(24, 24);
        const QColor color(swatch.rgb);
        button->setStyleSheet(QStringLiteral(
          "QToolButton { background: %1; border: 2px solid #4a3d35; border-radius: 4px; padding: 0; }"
          "QToolButton:checked { border: 2px solid #f2ece7; }").arg(color.name()));
        connect(button, &QToolButton::clicked, this, [this, color] { setColor(color); });
        m_colorButtons.append(button);
        optionsRow->addWidget(button);
    }
    optionsRow->addSpacing(16);
    optionsRow->addWidget(new QLabel(tr("Size:"), this));
    auto* smaller = new QToolButton(this);
    smaller->setObjectName(QStringLiteral("thicknessDown"));
    smaller->setText(QStringLiteral("−"));
    connect(smaller, &QToolButton::clicked, this, [this] { stepThickness(-1); });
    optionsRow->addWidget(smaller);
    m_sizeLabel = new QLabel(QStringLiteral("1.0"), this);
    m_sizeLabel->setObjectName(QStringLiteral("thicknessLabel"));
    optionsRow->addWidget(m_sizeLabel);
    auto* bigger = new QToolButton(this);
    bigger->setObjectName(QStringLiteral("thicknessUp"));
    bigger->setText(QStringLiteral("+"));
    connect(bigger, &QToolButton::clicked, this, [this] { stepThickness(1); });
    optionsRow->addWidget(bigger);
    optionsRow->addStretch();
    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("statusLabel"));
    optionsRow->addWidget(m_status);

    m_autoClose = new QCheckBox(tr("Close after copy/save"), this);
    m_autoClose->setObjectName(QStringLiteral("autoCloseCheck"));
    m_autoClose->setChecked(true);
    m_autoClose->setToolTip(tr("Close the editor after Copy or Save; untick to keep it open"));
    optionsRow->addWidget(m_autoClose);

    m_themeToggle = new QCheckBox(tr("Dark theme"), this);
    m_themeToggle->setObjectName(QStringLiteral("themeToggle"));
    m_themeToggle->setToolTip(tr("Switch between the light (default) and dark editor theme"));
    connect(m_themeToggle, &QCheckBox::toggled, this, [this](bool dark) { applyTheme(dark); });
    optionsRow->addWidget(m_themeToggle);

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
    layout->addLayout(toolsRow);
    layout->addLayout(optionsRow);
    layout->addWidget(m_canvas, 1);
    layout->addWidget(m_history);

    // Defaults: accent colour, thickness 1.0.
    setColor(QColor(Swatches[0].rgb));

    saveToHistory(image);
    refreshHistory();
}

QImage PreviewWindow::renderedImage() const
{
    return m_canvas->rendered();
}

QString PreviewWindow::historyDirectory()
{
    return historyDir();
}

QString PreviewWindow::latestHistoryImage()
{
    const QDir dir(historyDir());
    const QFileInfoList files = dir.entryInfoList(
      { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") },
      QDir::Files,
      QDir::Time);
    return files.isEmpty() ? QString() : files.first().absoluteFilePath();
}

void PreviewWindow::confirmAndClose(const QString& message, int milliseconds)
{
    m_status->setText(message);
    if (autoCloseOnAction()) {
        QTimer::singleShot(milliseconds, this, [this] { accept(); });
    }
}

bool PreviewWindow::autoCloseOnAction() const
{
    return m_autoClose && m_autoClose->isChecked();
}

void PreviewWindow::applyTheme(bool dark)
{
    if (dark) {
        setStyleSheet(QStringLiteral(
          "QDialog { background: #1c1815; color: #f2ece7; }"
          "QLabel { color: #b8aca3; }"
          "QCheckBox { color: #f2ece7; font-size: 13px; }"
          "QToolButton, QPushButton { background: #2a2320; color: #f2ece7; border: 1px solid #4a3d35;"
          " border-radius: 6px; padding: 4px 8px; }"
          "QToolButton:hover, QPushButton:hover { border-color: #ff6a3d; }"
          "QToolButton:checked { background: #ff6a3d; color: #1a0e08; border-color: #ff6a3d; }"
          "QPushButton#copyButton { background: #ff6a3d; color: #1a0e08; font-weight: 700; }"
          "QListWidget { background: #241d19; border: 1px solid #332a24; }"));
    } else {
        setStyleSheet(QStringLiteral(
          "QDialog { background: #f3f0ec; color: #1f1a16; }"
          "QLabel { color: #5a5148; }"
          "QCheckBox { color: #1f1a16; font-size: 13px; }"
          "QToolButton, QPushButton { background: #ffffff; color: #1f1a16; border: 1px solid #cfc6bd;"
          " border-radius: 6px; padding: 4px 8px; }"
          "QToolButton:hover, QPushButton:hover { border-color: #ff6a3d; }"
          "QToolButton:checked { background: #ff6a3d; color: #1a0e08; border-color: #ff6a3d; }"
          "QPushButton#copyButton { background: #ff6a3d; color: #1a0e08; font-weight: 700; }"
          "QListWidget { background: #ffffff; border: 1px solid #cfc6bd; }"));
    }
}

void PreviewWindow::setTool(Tool tool)
{
    m_canvas->setTool(tool);
    for (int i = 0; i < m_toolButtons.size(); ++i) {
        m_toolButtons.at(i)->setChecked(m_toolOrder.at(i) == tool);
    }
}

void PreviewWindow::setColor(const QColor& color)
{
    m_canvas->setColor(color);
    setColorChecked(color);
}

void PreviewWindow::setColorChecked(const QColor& color)
{
    for (int i = 0; i < m_colorButtons.size(); ++i) {
        m_colorButtons.at(i)->setChecked(QColor(Swatches[i].rgb) == color);
    }
}

void PreviewWindow::stepThickness(int direction)
{
    m_thicknessIndex = qBound(0, m_thicknessIndex + direction, ThicknessStepCount - 1);
    m_canvas->setThicknessIndex(m_thicknessIndex);
    m_sizeLabel->setText(QString::number(ThicknessSteps[m_thicknessIndex], 'f', 1));
}

void PreviewWindow::saveToHistory(const QImage& image)
{
    QDir dir(historyDir());
    if (!dir.mkpath(QStringLiteral("."))) {
        return;
    }
    // Keep the history directory private to the user as well.
    QFile::setPermissions(dir.absolutePath(),
                         QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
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
        // Decode the thumbnail at the strip's icon size instead of loading the
        // full capture into memory.
        QImageReader reader(info.absoluteFilePath());
        reader.setAutoTransform(true);
        const QSize original = reader.size();
        if (original.isValid()) {
            reader.setScaledSize(original.scaled(QSize(96, 64), Qt::KeepAspectRatio));
        }
        const QImage thumb = reader.read();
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
    if (event->matches(QKeySequence::Redo)) {
        m_canvas->redo();
        event->accept();
        return;
    }
    QDialog::keyPressEvent(event); // Escape rejects via QDialog
}
