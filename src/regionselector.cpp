#include "regionselector.h"

#include <QColor>
#include <QCursor>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QScreen>
#include <QShowEvent>
#include <QWindow>

namespace {
constexpr int MinimumSelection = 3;
constexpr int MoveStep = 1;
constexpr int FastMoveStep = 10;

const QColor SelectionAccent(255, 106, 61);
const QColor LabelBackground(20, 20, 24, 215);

QImage withUnitPixelRatio(const QPixmap& pixmap)
{
    // The image is addressed in plain pixels, so the capture's scale must not
    // be applied a second time while drawing.
    QImage image = pixmap.toImage();
    image.setDevicePixelRatio(1.0);
    return image;
}
} // namespace

RegionSelector::RegionSelector(const ScreenCapture& capture,
                               const QRect& screenGeometry,
                               std::optional<Action> autoAcceptAction)
  : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
  , m_image(withUnitPixelRatio(capture.image))
  , m_screenGeometry(screenGeometry)
  , m_captureGeometry(capture.geometry)
  , m_devicePixelRatio(capture.devicePixelRatio)
  , m_autoAcceptAction(autoAcceptAction)
{
    setWindowTitle(tr("Fireshot"));
    setCursor(Qt::CrossCursor);
    setFocusPolicy(Qt::StrongFocus);
}

void RegionSelector::showFullScreenOnScreen()
{
    setGeometry(m_screenGeometry);
    // The native window only exists once created; before that there is no
    // handle to assign a screen to.
    create();
    QWindow* window = windowHandle();
    QScreen* screen = QGuiApplication::screenAt(m_screenGeometry.center());
    if (window && screen) {
        // Wayland compositors choose the output for a window; this asks for
        // the one the selector is meant to cover.
        window->setScreen(screen);
    }
    showFullScreen();
}

QRect RegionSelector::selection() const
{
    return m_selection;
}

void RegionSelector::accept(Action action)
{
    hide();
    emit regionChosen(toDesktop(m_selection), action);
}

void RegionSelector::moveSelection(int dx, int dy)
{
    const QRect limits = rect();
    dx = qBound(limits.left() - m_selection.left(), dx, limits.right() - m_selection.right());
    dy = qBound(limits.top() - m_selection.top(), dy, limits.bottom() - m_selection.bottom());
    m_selection.translate(dx, dy);
    update();
}

void RegionSelector::resizeSelection(int dx, int dy)
{
    const QRect before = m_selection;
    m_selection.setRight(m_selection.right() + dx);
    m_selection.setBottom(m_selection.bottom() + dy);
    m_selection = m_selection & rect();
    if (m_selection.width() < MinimumSelection || m_selection.height() < MinimumSelection) {
        m_selection = before;
    }
    update();
}

void RegionSelector::updateDrag(const QPoint& position)
{
    m_selection = QRect(m_dragOrigin, position).normalized() & rect();
    update();
}

QRectF RegionSelector::imageSourceFor(const QRect& desktopRect) const
{
    return scaledRect(QRectF(desktopRect.translated(-m_captureGeometry.topLeft())),
                      m_devicePixelRatio);
}

QRect RegionSelector::toDesktop(const QRect& localRect) const
{
    // Full screen on its screen, so the widget's origin is the screen's.
    return localRect.translated(m_screenGeometry.topLeft());
}

void RegionSelector::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF whole(0, 0, width(), height());
    painter.drawImage(whole, m_image, imageSourceFor(m_screenGeometry));
    painter.fillRect(whole, QColor(0, 0, 0, 112));

    if (m_selection.isEmpty()) {
        return;
    }

    // The selected part is shown undimmed.
    const QRectF local(m_selection);
    painter.drawImage(local, m_image, imageSourceFor(toDesktop(m_selection)));
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(SelectionAccent, 2));
    painter.drawRect(local.adjusted(1, 1, -1, -1));

    const QString label = tr("%1 x %2").arg(m_selection.width()).arg(m_selection.height());
    const QSize labelSize = QFontMetrics(font()).size(Qt::TextSingleLine, label) + QSize(12, 8);
    QRectF box(local.left(), local.top() - labelSize.height() - 4, labelSize.width(), labelSize.height());
    if (box.top() < 0) {
        box.moveTop(local.bottom() + 4);
    }
    painter.fillRect(box, LabelBackground);
    painter.setPen(Qt::white);
    painter.drawText(box, Qt::AlignCenter, label);
}

void RegionSelector::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    m_dragOrigin = event->pos();
    m_dragging = true;
    m_selection = QRect();
    update();
}

void RegionSelector::mouseMoveEvent(QMouseEvent* event)
{
    if (!m_dragging) {
        return;
    }
    updateDrag(event->pos());
}

void RegionSelector::mouseReleaseEvent(QMouseEvent* event)
{
    if (!m_dragging || event->button() != Qt::LeftButton) {
        return;
    }
    m_dragging = false;
    updateDrag(event->pos());

    if (m_selection.width() < MinimumSelection || m_selection.height() < MinimumSelection) {
        // A click without a drag is how other screenshot tools cancel; keep that.
        m_selection = QRect();
        hide();
        emit cancelled();
        return;
    }
    if (m_autoAcceptAction) {
        accept(*m_autoAcceptAction);
    }
}

void RegionSelector::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && !m_selection.isEmpty()) {
        accept(m_autoAcceptAction.value_or(Action::Copy));
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}

void RegionSelector::keyPressEvent(QKeyEvent* event)
{
    if (event->matches(QKeySequence::Cancel) || event->key() == Qt::Key_Escape) {
        hide();
        emit cancelled();
        return;
    }
    if (m_selection.isEmpty()) {
        QWidget::keyPressEvent(event);
        return;
    }

    if (event->matches(QKeySequence::Copy) || event->key() == Qt::Key_Return
        || event->key() == Qt::Key_Enter) {
        accept(Action::Copy);
        return;
    }
    if (event->matches(QKeySequence::Save)) {
        accept(Action::Save);
        return;
    }

    const int step = event->modifiers().testFlag(Qt::ControlModifier) ? FastMoveStep : MoveStep;
    int dx = 0;
    int dy = 0;
    switch (event->key()) {
    case Qt::Key_Left:
        dx = -step;
        break;
    case Qt::Key_Right:
        dx = step;
        break;
    case Qt::Key_Up:
        dy = -step;
        break;
    case Qt::Key_Down:
        dy = step;
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }

    if (event->modifiers().testFlag(Qt::ShiftModifier)) {
        resizeSelection(dx, dy);
    } else {
        moveSelection(dx, dy);
    }
}

void RegionSelector::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    activateWindow();
}
