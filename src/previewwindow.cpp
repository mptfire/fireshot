#include "previewwindow.h"

#include "output.h"

#include <QBuffer>
#include <QCheckBox>
#include <QColor>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QHBoxLayout>
#include <QImageReader>
#include <QInputDialog>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLineF>
#include <QListWidget>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPolygonF>
#include <QProcess>
#include <QPushButton>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <cmath>
#include <utility>

#include <sys/stat.h>
#include <unistd.h>

namespace {
constexpr int DefaultHistory = 30;
constexpr qint64 HistoryMaxBytes = 250 * 1024;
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

QString saveHistoryImage(const QImage& image, const QDir& dir, const QString& base)
{
    if (image.isNull()) {
        return QString();
    }

    const QImage clean = Output::sanitizeForExport(image);
    auto writeAtomic = [&dir, &base](const QByteArray& bytes, const char* extension) {
        if (bytes.isEmpty()) {
            return QString();
        }
        const QString path = dir.filePath(base + QLatin1Char('.') + QLatin1String(extension));
        return Output::writePrivateBytes(path, bytes) ? path : QString();
    };

    QByteArray png;
    QBuffer pngBuffer(&png);
    if (pngBuffer.open(QIODevice::WriteOnly) && clean.save(&pngBuffer, "PNG") && !png.isEmpty()
        && png.size() <= HistoryMaxBytes) {
        return writeAtomic(png, "png");
    }

    QImage work = clean;
    for (int round = 0; round < 6; ++round) {
        for (int quality = 90; quality >= 40; quality -= 10) {
            QByteArray jpeg;
            QBuffer buffer(&jpeg);
            if (buffer.open(QIODevice::WriteOnly) && work.save(&buffer, "JPEG", quality)
                && !jpeg.isEmpty() && jpeg.size() <= HistoryMaxBytes) {
                return writeAtomic(jpeg, "jpg");
            }
        }
        if (work.width() <= 16 || work.height() <= 16) {
            break;
        }
        work = work.scaled(qMax(16, work.width() * 3 / 4),
                           qMax(16, work.height() * 3 / 4),
                           Qt::KeepAspectRatio,
                           Qt::SmoothTransformation);
    }

    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    if (buffer.open(QIODevice::WriteOnly) && work.save(&buffer, "JPEG", 40) && !jpeg.isEmpty()) {
        return writeAtomic(jpeg, "jpg");
    }
    return QString();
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

    if (shape.kind == PreviewWindow::Tool::Redact) {
        // Irreversible solid opaque block for redacting passwords/tokens/PII.
        const QRectF area = QRectF(first, last).normalized().intersected(QRectF(image.rect()));
        if (!area.isEmpty()) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(17, 17, 17));
            painter.drawRect(area);
        }
        return;
    }

    if (shape.kind == PreviewWindow::Tool::Pixelate) {
        const QRect area = QRectF(first, last).normalized().toRect().intersected(image.rect());
        if (area.isEmpty()) {
            return;
        }
        // Larger minimum block + smooth downscale; still advisory-only for secrets.
        const int block = qMax(12, image.width() / 90);
        const QImage small = image.copy(area).scaled(qMax(1, area.width() / block),
                                                     qMax(1, area.height() / block),
                                                     Qt::IgnoreAspectRatio,
                                                     Qt::SmoothTransformation);
        painter.drawImage(area.topLeft(),
                          small.scaled(area.size(), Qt::IgnoreAspectRatio, Qt::FastTransformation));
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
        m_scaled = QPixmap();
        m_scaledSize = QSize();
        m_scaledKey = -1;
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

    // True when at least one solid-redaction shape is present; the exported
    // image then differs from the auto-saved (unredacted) history entry.
    bool hasRedaction() const
    {
        for (const Shape& shape : m_shapes) {
            if (shape.kind == PreviewWindow::Tool::Redact) {
                return true;
            }
        }
        return false;
    }

    std::function<QString(const QPoint&)> textPrompt;

    QImage rendered() const
    {
        QImage result = m_image.copy();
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
        if (m_image.isNull() || m_image.width() <= 0 || m_image.height() <= 0) {
            return;
        }
        const QRectF target = fitRect(m_image.size(), size());
        if (target.isEmpty()) {
            return;
        }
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

        // Firm border around the image area.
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
        if (m_image.isNull() || m_image.width() <= 0 || m_image.height() <= 0) {
            return QPointF();
        }
        const QRectF target = fitRect(m_image.size(), size());
        if (target.width() <= 0.0) {
            return QPointF();
        }
        const qreal scale = target.width() / m_image.width();
        return QPointF(qBound<qreal>(0, (widgetPoint.x() - target.left()) / scale, m_image.width()),
                       qBound<qreal>(0, (widgetPoint.y() - target.top()) / scale, m_image.height()));
    }

    QImage m_image;
    QPixmap m_scaled;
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

PreviewWindow::PreviewWindow(const QImage& image, QWidget* parent, bool recordHistory)
  : QDialog(parent)
{
    setWindowTitle(tr("Fireshot — editor"));
    setFixedSize(1100, 760);
    applyTheme(false);

    m_closeTimer = new QTimer(this);
    m_closeTimer->setSingleShot(true);
    connect(m_closeTimer, &QTimer::timeout, this, [this] {
        if (autoCloseOnAction()) {
            accept();
        }
    });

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
        const char* tip;
    };
    const ToolDef toolDefs[] = {
        { Tool::Arrow, "arrowButton", "Arrow", "Draw an arrow" },
        { Tool::Line, "lineButton", "Line", "Draw a straight line" },
        { Tool::Rectangle, "rectButton", "Rectangle", "Draw a rectangle" },
        { Tool::Ellipse, "ellipseButton", "Ellipse", "Draw an ellipse" },
        { Tool::Pencil, "pencilButton", "Pencil", "Freehand pencil" },
        { Tool::Marker, "markerButton", "Marker", "Translucent highlighter" },
        { Tool::Text, "textButton", "Text", "Add text label" },
        { Tool::Redact, "redactButton", "Redact", "Solid opaque block (safe for secrets/PII)" },
        { Tool::Pixelate, "pixelateButton", "Pixelate",
          "Visual blur only — use Redact for passwords or sensitive text" },
    };

    auto* toolsRow = new QHBoxLayout;
    for (const ToolDef& def : toolDefs) {
        auto* button = new QToolButton(this);
        button->setObjectName(QString::fromLatin1(def.objectName));
        button->setText(tr(def.label));
        button->setToolTip(tr(def.tip));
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

    auto* captureButton = new QPushButton(tr("Capture"), this);
    captureButton->setObjectName(QStringLiteral("captureButton"));
    captureButton->setToolTip(tr("Close the editor and open the capture window"));
    connect(captureButton, &QPushButton::clicked, this, [this] {
        if (!QProcess::startDetached(QCoreApplication::applicationFilePath(),
                                     { QStringLiteral("launcher") })) {
            showStatus(tr("Could not launch capture window."));
            return;
        }
        m_actionCompleted = true; // Do not treat switching to launcher as a discard wipe.
        reject();
    });

    toolsRow->addWidget(copyButton);
    toolsRow->addWidget(saveButton);
    toolsRow->addWidget(closeButton);
    toolsRow->addWidget(captureButton);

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
          "QToolButton:checked { border: 2px solid #f2ece7; }")
                                .arg(color.name()));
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

    auto* clearHistoryBtn = new QToolButton(this);
    clearHistoryBtn->setObjectName(QStringLiteral("clearHistoryButton"));
    clearHistoryBtn->setText(tr("Clear history"));
    clearHistoryBtn->setToolTip(tr("Permanently delete all saved capture history thumbnails"));
    connect(clearHistoryBtn, &QToolButton::clicked, this, &PreviewWindow::clearHistory);
    optionsRow->addWidget(clearHistoryBtn);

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

    hardenExistingHistoryFiles(historyDir());
    if (recordHistory) {
        saveToHistory(image);
    }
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
      QDir::Files | QDir::NoSymLinks,
      QDir::Time);
    return files.isEmpty() ? QString() : files.first().absoluteFilePath();
}

void PreviewWindow::replaceHistoryWithRedacted(const QImage& annotated)
{
    // If solid redaction was applied, the auto-saved history entry still holds
    // the unredacted capture: replace it with the exported (redacted) image.
    if (!m_canvas || !m_canvas->hasRedaction() || m_sessionHistoryPath.isEmpty()) {
        return;
    }
    const QFileInfo info(m_sessionHistoryPath);
    QFile::remove(m_sessionHistoryPath);
    m_sessionHistoryPath = QString();
    // Re-save the redacted render under the same base name. The extension can
    // flip (.png <-> .jpg around the 250 KB cap); the old file is removed first.
    // If the name is taken again (O_EXCL collision), retry with a numeric suffix.
    const QString base = info.completeBaseName();
    const QDir dir(historyDir());
    QString saved = saveHistoryImage(annotated, dir, base);
    for (int attempt = 1; saved.isEmpty() && attempt < 100; ++attempt) {
        saved = saveHistoryImage(annotated, dir, QStringLiteral("%1-%2").arg(base).arg(attempt));
    }
    if (!saved.isEmpty()) {
        m_sessionHistoryPath = saved;
    }
    refreshHistory();
}

void PreviewWindow::wireDefaultActions(const QString& saveTargetDir,
                                       std::function<void(const QString&)> logFn)
{
    auto emitLog = [log = std::move(logFn)](const QString& msg) {
        if (log) {
            log(msg);
        }
    };

    connect(this, &PreviewWindow::copyRequested, this, [this, emitLog](const QImage& annotated) {
        QString error;
        if (!Output::copyToClipboard(annotated, &error)) {
            showStatus(error);
            emitLog(error);
            return;
        }
        m_actionCompleted = true;
        replaceHistoryWithRedacted(annotated);
        emitLog(tr("Copied to the clipboard."));
        confirmAndClose(tr("Copied to clipboard"));
    });

    connect(this,
            &PreviewWindow::saveRequested,
            this,
            [this, saveTargetDir, emitLog](const QImage& annotated) {
                QString error;
                const QString destination =
                  saveTargetDir.isEmpty() ? Output::defaultDirectory() : saveTargetDir;
                const QString target = Output::writeUniquePng(annotated, destination, &error);
                if (target.isEmpty()) {
                    showStatus(error);
                    emitLog(error);
                    return;
                }
                m_actionCompleted = true;
                replaceHistoryWithRedacted(annotated);
                const QString msg = tr("Saved to %1").arg(target);
                emitLog(msg);
                confirmAndClose(msg);
            });
}

void PreviewWindow::showStatus(const QString& message)
{
    m_status->setText(message);
}

void PreviewWindow::confirmAndClose(const QString& message, int milliseconds)
{
    m_actionCompleted = true;
    m_status->setText(message);
    if (autoCloseOnAction()) {
        m_closeTimer->start(qMax(0, milliseconds));
    } else {
        m_closeTimer->stop();
    }
}

bool PreviewWindow::autoCloseOnAction() const
{
    return m_autoClose && m_autoClose->isChecked();
}

void PreviewWindow::reject()
{
    // If the user discards a brand-new capture without copying/saving it,
    // remove its auto-saved history entry so unredacted/aborted captures don't linger.
    if (!m_actionCompleted && !m_sessionHistoryPath.isEmpty()) {
        QFile::remove(m_sessionHistoryPath);
        m_sessionHistoryPath.clear();
    }
    QDialog::reject();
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

void PreviewWindow::hardenExistingHistoryFiles(const QString& dirPath)
{
    if (!QFileInfo::exists(dirPath)) {
        return;
    }
    if (!Output::ensurePrivateDirectory(dirPath)) {
        return;
    }
    const QDir dir(dirPath);
    const QFileInfoList files = dir.entryInfoList(
      { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") },
      QDir::Files | QDir::NoSymLinks);
    for (const QFileInfo& info : files) {
        const QByteArray native = QFile::encodeName(info.absoluteFilePath());
        struct stat st{};
        if (::lstat(native.constData(), &st) == 0 && S_ISREG(st.st_mode)
            && st.st_uid == ::geteuid() && (st.st_mode & 0777) != 0600) {
            (void)::chmod(native.constData(), 0600);
        }
    }
}

void PreviewWindow::saveToHistory(const QImage& image)
{
    const QString path = historyDir();
    if (!Output::ensurePrivateDirectory(path)) {
        return;
    }
    const QDir dir(path);
    const QString stamp =
      QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd_HH-mm-ss-zzz"));
    m_sessionHistoryPath = saveHistoryImage(image, dir, QStringLiteral("fireshot_%1").arg(stamp));
    if (m_sessionHistoryPath.isEmpty()) {
        return;
    }

    const QFileInfoList files = dir.entryInfoList(
      { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") },
      QDir::Files | QDir::NoSymLinks,
      QDir::Time);
    for (int i = DefaultHistory; i < files.size(); ++i) {
        QFile::remove(files.at(i).absoluteFilePath());
    }
}

void PreviewWindow::clearHistory()
{
    const QDir dir(historyDir());
    const QFileInfoList files = dir.entryInfoList(
      { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") },
      QDir::Files | QDir::NoSymLinks);
    for (const QFileInfo& info : files) {
        QFile::remove(info.absoluteFilePath());
    }
    m_sessionHistoryPath.clear();
    refreshHistory();
    showStatus(tr("History cleared."));
}

void PreviewWindow::refreshHistory()
{
    m_history->blockSignals(true);
    m_history->clear();
    const QDir dir(historyDir());
    const QFileInfoList files = dir.entryInfoList(
      { QStringLiteral("fireshot_*.png"), QStringLiteral("fireshot_*.jpg") },
      QDir::Files | QDir::NoSymLinks,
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
    const QFileInfo info(path);
    if (info.isSymLink() || !info.isFile()) {
        return;
    }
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
