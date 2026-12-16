#include "countdownbadge.h"

#include "countdowncontroller.h"

#include <QColor>
#include <QFont>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QScreen>
#include <QShowEvent>

namespace {
constexpr int BadgeWidth = 288;
constexpr int BadgeHeight = 132;
constexpr int BottomMargin = 72;
constexpr int AdjustStepMs = 5000;

// Qt measures arc angles in sixteenths of a degree.
constexpr int FullCircle = 360 * 16;

const QColor BadgeBackground(20, 20, 24, 215);
const QColor BadgeAccent(255, 106, 61);
const QColor BadgeText(255, 255, 255);
const QColor BadgeMutedText(255, 255, 255, 150);
const QColor BadgeTrack(255, 255, 255, 40);
} // namespace

CountdownBadge::CountdownBadge(CountdownController* controller)
  : QWidget(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint)
  , m_controller(controller)
{
    Q_ASSERT(controller);
    setAttribute(Qt::WA_TranslucentBackground);
    setFocusPolicy(Qt::StrongFocus);
    setWindowTitle(tr("Fireshot countdown"));
    resize(BadgeWidth, BadgeHeight);

    connect(controller,
            &CountdownController::remainingTimeChanged,
            this,
            &CountdownBadge::onRemainingTimeChanged);
    connect(controller, &CountdownController::finished, this, &CountdownBadge::closeAndDelete);
    connect(controller, &CountdownController::cancelled, this, &CountdownBadge::closeAndDelete);
}

void CountdownBadge::placeOn(QScreen* screen)
{
    const QRect available = screen->availableGeometry();
    move(available.center().x() - width() / 2, available.bottom() - height() - BottomMargin + 1);
}

int CountdownBadge::displayedSeconds() const
{
    return (m_remainingMs + 999) / 1000;
}

void CountdownBadge::onRemainingTimeChanged(int remainingMilliseconds)
{
    m_remainingMs = remainingMilliseconds;
    update();
}

void CountdownBadge::closeAndDelete()
{
    // Hidden at once so the badge is not in the capture; the object goes away
    // with the next event loop pass.
    hide();
    deleteLater();
}

void CountdownBadge::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QPainterPath pill;
    pill.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 18, 18);
    painter.fillPath(pill, BadgeBackground);

    // Progress ring: full when the countdown starts, empty when it ends.
    const QRectF ring(18, 18, 96, 96);
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(BadgeTrack, 7));
    painter.drawEllipse(ring);

    const int total = m_controller->totalMilliseconds();
    const qreal fraction =
      total > 0 ? qreal(m_remainingMs) / qreal(total) : qreal(0);
    QPen progressPen(BadgeAccent, 7);
    progressPen.setCapStyle(Qt::RoundCap);
    painter.setPen(progressPen);
    // Start at 12 o'clock and run clockwise.
    painter.drawArc(ring, 90 * 16, -qRound(qBound(qreal(0), fraction, qreal(1)) * FullCircle));

    QFont digitsFont = font();
    digitsFont.setPointSize(34);
    digitsFont.setWeight(QFont::Bold);
    painter.setFont(digitsFont);
    painter.setPen(BadgeText);
    painter.drawText(ring, Qt::AlignCenter, QString::number(displayedSeconds()));

    const qreal textLeft = ring.right() + 16;
    const qreal textWidth = width() - textLeft - 16;

    QFont titleFont = font();
    titleFont.setPointSize(9);
    titleFont.setWeight(QFont::DemiBold);
    painter.setFont(titleFont);
    painter.setPen(BadgeAccent);
    painter.drawText(QRectF(textLeft, 28, textWidth, 20),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     tr("CAPTURING IN"));

    QFont hintFont = font();
    hintFont.setPointSize(10);
    painter.setFont(hintFont);
    painter.setPen(BadgeText);
    painter.drawText(QRectF(textLeft, 50, textWidth, 20),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     tr("Click or Esc cancels"));
    painter.setPen(BadgeMutedText);
    painter.drawText(QRectF(textLeft, 72, textWidth, 20),
                     Qt::AlignLeft | Qt::AlignVCenter,
                     tr("+ / - shifts by 5 s"));
}

void CountdownBadge::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        emit cancelRequested();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void CountdownBadge::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
    case Qt::Key_Escape:
        emit cancelRequested();
        break;
    case Qt::Key_Plus:
    case Qt::Key_Equal:
    case Qt::Key_Up:
        m_controller->extend(AdjustStepMs);
        break;
    case Qt::Key_Minus:
    case Qt::Key_Underscore:
    case Qt::Key_Down:
        m_controller->extend(-AdjustStepMs);
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    event->accept();
}

void CountdownBadge::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    // Asked for, not guaranteed: Wayland compositors decide who gets focus.
    raise();
    activateWindow();
}
