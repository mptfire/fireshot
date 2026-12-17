#include "capturegeometry.h"

QRectF scaledRect(const QRectF& rectangle, qreal factor)
{
    return QRectF(rectangle.x() * factor,
                  rectangle.y() * factor,
                  rectangle.width() * factor,
                  rectangle.height() * factor);
}

QRect imageRectFor(const ScreenCapture& capture, const QRect& desktopRect)
{
    const QRectF local(desktopRect.translated(-capture.geometry.topLeft()));
    return scaledRect(local, capture.devicePixelRatio).toRect() & capture.image.rect();
}

QImage crop(const ScreenCapture& capture, const QRect& desktopRect)
{
    const QRect pixels = imageRectFor(capture, desktopRect);
    if (pixels.isEmpty()) {
        return QImage();
    }
    QImage part = capture.image.copy(pixels).toImage();
    // Output is in image pixels; the scale of the whole-desktop capture must
    // not leak into it.
    part.setDevicePixelRatio(1.0);
    return part;
}
