#include "countdownpaint.h"

#include <QPainter>
#include <QString>

namespace CountdownPaint {

void drawRingAndSeconds(QPainter* painter,
                        const QRectF& ring,
                        int remainingMs,
                        int totalMs,
                        const QFont& digitsFont,
                        qreal penWidth)
{
    if (!painter || ring.isEmpty()) {
        return;
    }
    painter->save();
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(Track, penWidth));
    painter->drawEllipse(ring);

    const qreal fraction = totalMs > 0 ? qreal(remainingMs) / qreal(totalMs) : qreal(0);
    QPen progress(Accent, penWidth);
    progress.setCapStyle(Qt::RoundCap);
    painter->setPen(progress);
    painter->drawArc(ring, 90 * 16, -qRound(qBound(qreal(0), fraction, qreal(1)) * 360 * 16));

    painter->setFont(digitsFont);
    painter->setPen(Text);
    painter->drawText(ring, Qt::AlignCenter, QString::number((remainingMs + 999) / 1000));
    painter->restore();
}

}
