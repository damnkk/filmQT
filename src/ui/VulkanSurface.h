#pragma once
#include "engine/VulkanImage.h"
#include <QRhiWidget>

bool initializeVulkanEngine(QWidget &window);

class VulkanSurface final : public QRhiWidget {
public:
    explicit VulkanSurface(QWidget *parent);
    void present(film::ImagePtr next);

private:
    void initialize(QRhiCommandBuffer *) override { dirty = true; }
    void render(QRhiCommandBuffer *cb) override;
    void releaseResources() override;

    film::ImagePtr result;
    bool dirty = false;
    bool failed = false;
};
