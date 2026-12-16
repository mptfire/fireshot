#ifndef FIRESHOT_CAPTUREGEOMETRY_H
#define FIRESHOT_CAPTUREGEOMETRY_H

#include <QImage>
#include <QMetaType>
#include <QPixmap>
#include <QRect>
#include <QRectF>

// A rectangle's position and size multiplied by a factor. QRectF has no
// scaling operator.
QRectF scaledRect(const QRectF& rectangle, qreal factor);

// One capture of the whole desktop, with the mapping from logical desktop
// coordinates to image pixels.
struct ScreenCapture
{
    QPixmap image;
    // Logical desktop area the image covers.
    QRect geometry;
    // Image pixels per logical pixel.
    qreal devicePixelRatio = 1.0;

    bool isNull() const { return image.isNull(); }
};

Q_DECLARE_METATYPE(ScreenCapture)

// Converts a logical desktop rectangle to image pixels and clips it to the
// image. Empty when the rectangle lies outside the capture.
QRect imageRectFor(const ScreenCapture& capture, const QRect& desktopRect);

// The part of the capture covering desktopRect, in image pixels. Null when the
// rectangle lies outside the capture.
QImage crop(const ScreenCapture& capture, const QRect& desktopRect);

#endif
