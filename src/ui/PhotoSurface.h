#pragma once
#include "engine/Renderer.h"
#include <QWidget>

// Physical pixels, relative to the full viewport. Only extent drives swapchain sizing.
struct Viewport {
    QSize extent;
    QRectF destination;
    QRect clip;
};

class PhotoSurface : public QWidget {
public:
    using QWidget::QWidget;
    virtual void present(film::RenderRequest frame) = 0;
    virtual void setView(const Viewport &view) = 0;
};

using SurfaceFactory = std::function<PhotoSurface *(QWidget *)>;
PhotoSurface *createVulkanSurface(QWidget *parent);
PhotoSurface *createRasterSurface(QWidget *parent);
