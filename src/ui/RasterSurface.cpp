#include "PhotoSurface.h"
#include <QPainter>

namespace {
class RasterSurface final : public PhotoSurface {
public:
    using PhotoSurface::PhotoSurface;

    void present(film::Frame frame) override {
        pixels = std::get<film::ImagePtr>(std::move(frame.data));
        update();
    }

    void setView(const Viewport &view) override {
        destination = view.destination;
        update();
    }

    void paintEvent(QPaintEvent *) override {
        if (!pixels) return;
        const auto format = pixels->format == film::PixelFormat::Gray8
            ? QImage::Format_Grayscale8 : QImage::Format_RGB888;
        // The read-only view borrows the frame storage for this paint only.
        const QImage image(pixels->pixels.data(), pixels->width, pixels->height, pixels->rowBytes, format);
        QPainter painter(this);
        painter.scale(1.0 / devicePixelRatioF(), 1.0 / devicePixelRatioF());
        painter.setRenderHint(QPainter::SmoothPixmapTransform, destination.width() < image.width());
        painter.drawImage(destination, image);
    }

private:
    film::ImagePtr pixels;
    QRectF destination;
};
}

PhotoSurface *createRasterSurface(QWidget *parent) { return new RasterSurface(parent); }
