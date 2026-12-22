#pragma once
#include "engine/VulkanImage.h"
#include <QWidget>

class VulkanSurface;

class Canvas : public QWidget {
    Q_OBJECT
public:
    Canvas();
    void present(film::ImagePtr frame, const QString &newPath = {});
    void resetView();
    void setZoom(double factor);

signals:
    void browse();
    void openRequested(const QString &path);
    void statusChanged(const QString &text);

protected:
    void paintEvent(QPaintEvent *) override;
    void resizeEvent(QResizeEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void mouseDoubleClickEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void dragEnterEvent(QDragEnterEvent *) override;
    void dropEvent(QDropEvent *) override;
    bool event(QEvent *) override;

private:
    void refresh();
    void zoomAt(double factor, QPointF anchor);
    VulkanSurface *surface;
    QSize imageSize;
    QRectF destination;
    QString filename;
    QPointF offset, last;
    double zoom = 1;
    bool fit = true;
};
