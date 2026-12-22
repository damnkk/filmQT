#include "Canvas.h"
#include <QFileInfo>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

Canvas::Canvas(const SurfaceFactory &createSurface) : surface(createSurface(this)) {
    setAcceptDrops(true);
    surface->setAttribute(Qt::WA_TransparentForMouseEvents);
    surface->hide();
    setMinimumSize(280, 240);
    setCursor(Qt::PointingHandCursor);
}

void Canvas::present(film::RenderRequest frame, const QString &path, bool newSource) {
    imageSize = QSize(frame.source->width, frame.source->height);
    filename = QFileInfo(path).fileName();
    surface->present(std::move(frame));
    setCursor(Qt::OpenHandCursor);
    if (newSource) resetView();
    else refresh();
}

void Canvas::refresh() {
    update();
    if (imageSize.isEmpty()) return;
    const QSizeF pixels = imageSize;
    const double dpr = devicePixelRatioF();
    if (fit) {
        zoom = dpr * std::min((width() - 48) / pixels.width(), (height() - 48) / pixels.height());
    }
    const QSizeF size = pixels * (zoom / dpr);
    QPointF origin = QRectF(rect()).center() + offset - QPointF(size.width(), size.height()) / 2;
    origin = QPointF(std::round(origin.x() * dpr), std::round(origin.y() * dpr)) / dpr;
    destination = QRectF(origin, size);
    const QRect clip = destination.toAlignedRect().intersected(rect());
    surface->setVisible(!clip.isEmpty());
    surface->setMask(clip);
    const QSize extent = this->size() * dpr;
    const QRectF target(origin * dpr, size * dpr);
    surface->setView({extent, target, target.toAlignedRect().intersected(QRect(QPoint(), extent))});
    emit statusChanged(QString("%1    /    %2 × %3    /    %4%")
        .arg(filename).arg(pixels.width()).arg(pixels.height()).arg(zoom * 100, 0, 'f', 1));
}

void Canvas::resetView() {
    fit = true;
    offset = {};
    refresh();
}

void Canvas::zoomAt(double factor, QPointF anchor) {
    if (imageSize.isEmpty()) return;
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
    if (imageSize.isEmpty()) {
        p.setPen(Qt::white);
        p.drawText(rect(), Qt::AlignCenter, "Drop an image here or click to open");
    } else {
        p.fillRect(destination.adjusted(-12, -12, 12, 12), Qt::white);
    }
}

void Canvas::mousePressEvent(QMouseEvent *e) {
    if (e->button() != Qt::LeftButton) return;
    if (imageSize.isEmpty()) {
        emit browse();
        return;
    }
    last = e->position();
    setCursor(Qt::ClosedHandCursor);
}

void Canvas::mouseMoveEvent(QMouseEvent *e) {
    if (e->buttons().testFlag(Qt::LeftButton) && !imageSize.isEmpty()) {
        offset += e->position() - last;
        last = e->position();
        refresh();
    }
}

void Canvas::mouseReleaseEvent(QMouseEvent *) {
    if (!imageSize.isEmpty()) setCursor(Qt::OpenHandCursor);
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
    emit openRequested(e->mimeData()->urls().value(0).toLocalFile());
    e->acceptProposedAction();
}
