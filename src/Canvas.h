#pragma once
#include <QWidget>

class PhotoSurface;

class Canvas : public QWidget {
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr);
    void open(const QString &path);
    void resetView();
    void setZoom(double factor);

signals:
    void browse();
    void loaded(const QString &path);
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
    PhotoSurface *surface;
    QString filename;
    QPointF offset, last;
    double zoom = 1;
    bool fit = true;
};
