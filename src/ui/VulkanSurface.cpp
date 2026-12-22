#include "engine/VulkanPreview.h"
#include "PhotoSurface.h"
#include <QRhiWidget>
#include <QMessageBox>
#include <rhi/qrhi_platform.h>

namespace {
class PreviewWidget final : public QRhiWidget {
public:
    explicit PreviewWidget(QWidget *parent) : QRhiWidget(parent) {
        setApi(Api::Vulkan);
        connect(this, &QRhiWidget::renderFailed, this, [this] {
            if (failed) return;
            failed = true;
            QMessageBox::warning(this, "Preview", "Cannot create the Vulkan preview. Check the device and image size.");
        }, Qt::QueuedConnection);
        setAutoRenderTarget(false);
        setColorBufferFormat(TextureFormat::RGBA8);
    }

    void present(film::RenderRequest next) {
        request = std::move(next);
        setFixedColorBufferSize(request.source->width, request.source->height);
        dirty = true;
        update();
    }

private:
    void releaseResources() override {
        source.reset();
        uploaded.reset();
        dirty = true;
    }

    void initialize(QRhiCommandBuffer *) override { dirty = true; }

    void render(QRhiCommandBuffer *cb) override {
        if (!dirty || !request.source) return;
        if (rhi()->backend() != QRhi::Vulkan || colorTexture()->pixelSize() != fixedColorBufferSize()) {
            emit renderFailed();
            return;
        }
        const bool upload = uploaded != request.source;
        if (upload) {
            auto texture = std::unique_ptr<QRhiTexture>(rhi()->newTexture(
                QRhiTexture::RGBA8, fixedColorBufferSize(), 1, QRhiTexture::UsedAsTransferSource));
            if (!texture->create()) {
                emit renderFailed();
                return;
            }
            const auto &image = *request.source;
            const auto format = image.format == film::PixelFormat::Gray8
                ? QImage::Format_Grayscale8 : QImage::Format_RGB888;
            const QImage pixels(image.pixels.data(), image.width, image.height, image.rowBytes, format);
            const auto rgba = pixels.convertToFormat(QImage::Format_RGBA8888);
            if (rgba.isNull()) {
                emit renderFailed();
                return;
            }
            auto *batch = rhi()->nextResourceUpdateBatch();
            batch->uploadTexture(texture.get(), rgba);
            cb->resourceUpdate(batch);
            source = std::move(texture);
            uploaded = request.source;
        }

        // Flush the QRhi upload before recording into the same Vulkan command buffer.
        cb->beginExternal();
        const auto *vk = static_cast<const QRhiVulkanNativeHandles *>(rhi()->nativeHandles());
        const auto cmd = static_cast<const QRhiVulkanCommandBufferNativeHandles *>(cb->nativeHandles())->commandBuffer;
        const auto input = source->nativeTexture();
        const auto output = colorTexture()->nativeTexture();
        const film::VulkanPreview target{
            vk->physDev, vk->dev, vk->gfxQueueFamilyIdx, cmd, VkImage(input.object), VkImage(output.object),
            {uint32_t(request.source->width), uint32_t(request.source->height)}, VkImageLayout(output.layout),
            VkImageLayout(input.layout)};
        film::recordPreview(request, target);
        source->setNativeLayout(VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        colorTexture()->setNativeLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        cb->endExternal();
        dirty = false;
        failed = false;
    }

    film::RenderRequest request{};
    film::ImagePtr uploaded;
    std::unique_ptr<QRhiTexture> source;
    bool dirty = true;
    bool failed = false;
};

class VulkanSurface final : public PhotoSurface {
public:
    explicit VulkanSurface(QWidget *parent) : PhotoSurface(parent), widget(new PreviewWidget(this)) {}
    void present(film::RenderRequest request) override { widget->present(std::move(request)); }
    void setView(const Viewport &view) override {
        const auto dpr = devicePixelRatioF();
        widget->setGeometry(QRectF(view.destination.topLeft() / dpr, view.destination.size() / dpr).toRect());
    }
private:
    PreviewWidget *widget;
};
}

PhotoSurface *createVulkanSurface(QWidget *parent) { return new VulkanSurface(parent); }
