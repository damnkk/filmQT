#include "Canvas.h"
#include <OpenImageIO/imageio.h>
#include <QFileInfo>
#include <QMessageBox>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

// Keep the presentation surface at viewport size. Only the destination and clip change.
class PhotoSurface final : public QWidget {
public:
    using QWidget::QWidget;
    QImage image;
    QRectF destination;

    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, destination.width() < image.width());
        painter.drawImage(destination, image);
    }
};

Canvas::Canvas(QWidget *parent) : QWidget(parent), surface(new PhotoSurface(this)) {
    setAcceptDrops(true);
    surface->setAttribute(Qt::WA_TransparentForMouseEvents);
    surface->hide();
    setMinimumSize(280, 240);
    setCursor(Qt::PointingHandCursor);
}

void Canvas::open(const QString &path) {
    auto input = OIIO::ImageInput::open(path.toStdString());
    if (!input) {
        QMessageBox::warning(this, "Import", QString::fromStdString(OIIO::geterror()));
        return;
    }
    const auto &spec = input->spec();
    const int channels = spec.nchannels < 3 ? 1 : 3;
    QImage preview(spec.width, spec.height,
                   channels == 1 ? QImage::Format_Grayscale8 : QImage::Format_RGB888);
    if (preview.isNull() || spec.depth != 1 || spec.deep ||
        !input->read_image(0, 0, 0, channels, OIIO::TypeDesc::UINT8,
                           preview.bits(), channels, preview.bytesPerLine())) {
        QMessageBox::warning(this, "Import", "Cannot decode a 2D preview for " + path);
        return;
    }
    surface->image = std::move(preview);
    filename = QFileInfo(path).fileName();
    setCursor(Qt::OpenHandCursor);
    emit loaded(path);
    resetView();
}

void Canvas::refresh() {
    update();
    if (surface->image.isNull()) return;
    const QSizeF pixels = surface->image.size();
    const double dpr = devicePixelRatioF();
    if (fit) {
        zoom = dpr * std::min((width() - 48) / pixels.width(), (height() - 48) / pixels.height());
    }
    const QSizeF size = pixels * (zoom / dpr);
    QPointF origin = QRectF(rect()).center() + offset - QPointF(size.width(), size.height()) / 2;
    origin = QPointF(std::round(origin.x() * dpr), std::round(origin.y() * dpr)) / dpr;
    surface->destination = QRectF(origin, size);
    const QRect clip = surface->destination.toAlignedRect().intersected(rect());
    surface->setVisible(!clip.isEmpty());
    surface->setMask(clip);
    surface->update();
    emit statusChanged(QString("%1    /    %2 × %3    /    %4%")
        .arg(filename).arg(pixels.width()).arg(pixels.height()).arg(zoom * 100, 0, 'f', 1));
}

void Canvas::resetView() {
    fit = true;
    offset = {};
    refresh();
}

void Canvas::zoomAt(double factor, QPointF anchor) {
    if (surface->image.isNull()) return;
    fit = false;
    const auto delta = anchor - QRectF(rect()).center();
    offset = delta + (offset - delta) * (factor / zoom);
    zoom = factor;
    refresh();
}

void Canvas::setZoom(double factor) {
    zoomAt(factor, QRectF(rect()).center());
}

void Canvas::resizeEvent(QResizeEvent *) {
    surface->setGeometry(rect());
    refresh();
}

bool Canvas::event(QEvent *event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    if (event->type() == QEvent::DevicePixelRatioChange) refresh();
#endif
    return QWidget::event(event);
}

void Canvas::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.fillRect(rect(), QColor("#767676"));
    if (surface->image.isNull()) {
        p.setPen(Qt::white);
        p.drawText(rect(), Qt::AlignCenter, "Drop an image here or click to open");
    } else {
        p.fillRect(surface->destination.adjusted(-12, -12, 12, 12), Qt::white);
    }
}

void Canvas::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    if (surface->image.isNull()) {
        emit browse();
        return;
    }
    last = e->position();
    setCursor(Qt::ClosedHandCursor);
}

void Canvas::mouseMoveEvent(QMouseEvent *e) {
    if (e->buttons().testFlag(Qt::LeftButton) && !surface->image.isNull()) {
        offset += e->position() - last;
        last = e->position();
        refresh();
    }
}

void Canvas::mouseReleaseEvent(QMouseEvent *) {
    if (!surface->image.isNull()) setCursor(Qt::OpenHandCursor);
}

void Canvas::mouseDoubleClickEvent(QMouseEvent *) { resetView(); }

void Canvas::wheelEvent(QWheelEvent *e) {
    const double factor = zoom * std::pow(1.2, e->angleDelta().y() / 120.0);
    zoomAt(std::clamp(factor, std::min(zoom, 0.001), std::max(zoom, 64.0)), e->position());
}

void Canvas::dragEnterEvent(QDragEnterEvent *e) {
    if (e->mimeData()->urls().value(0).isLocalFile()) e->acceptProposedAction();
}

void Canvas::dropEvent(QDropEvent *e) {
    open(e->mimeData()->urls().value(0).toLocalFile());
    e->acceptProposedAction();
}
