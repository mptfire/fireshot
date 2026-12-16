#ifndef FIRESHOT_COUNTDOWNPAINT_H
#define FIRESHOT_COUNTDOWNPAINT_H

#include <QColor>
#include <QFont>
#include <QRectF>

class QPainter;

// Shared colours and drawing for countdown indicators: the standalone badge
// (delay before capture) and the region-anchored countdown (auto-capture)
// must look the same.
namespace CountdownPaint {

inline const QColor Background(20, 20, 24, 215);
inline const QColor Accent(255, 106, 61);
inline const QColor Text(255, 255, 255);
inline const QColor Track(255, 255, 255, 40);

// Draws a progress ring — full when the countdown starts, empty when it ends,
// starting at 12 o'clock, running clockwise — with the remaining seconds
// rounded up in its centre.
void drawRingAndSeconds(QPainter* painter,
                        const QRectF& ring,
                        int remainingMs,
                        int totalMs,
                        const QFont& digitsFont,
                        qreal penWidth);

}
#endif
