#include "VulkanSurface.h"
#include <QMessageBox>
#include <rhi/qrhi_platform.h>

namespace {
bool copyPreview(VkCommandBuffer cmd, VkDevice device, film::Image &result, VkImage preview,
                 VkExtent2D extent, VkImageLayout previousLayout) {
    if (!result.m_image || result.m_device != device || result.m_image == preview ||
        result.m_currentLayout == VK_IMAGE_LAYOUT_UNDEFINED ||
        result.m_extent.width != extent.width || result.m_extent.height != extent.height)
        return false;

    film::Image target;
    target.m_image = preview;
    target.m_currentLayout = previousLayout;
    if (previousLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        target.m_stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        target.m_access = VK_ACCESS_SHADER_READ_BIT;
    } else if (previousLayout != VK_IMAGE_LAYOUT_UNDEFINED && previousLayout != VK_IMAGE_LAYOUT_PREINITIALIZED) {
        target.m_stage = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
        target.m_access = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    }

    result.transition(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
    target.transition(cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                      VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkImageCopy region{};
    region.srcSubresource = region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.extent = {extent.width, extent.height, 1};
    vkCmdCopyImage(cmd, result.m_image, result.m_currentLayout, preview, target.m_currentLayout, 1, &region);
    target.transition(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                      VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
    return true;
}
}

VulkanSurface::VulkanSurface(QWidget *parent) : QRhiWidget(parent) {
    setApi(Api::Vulkan);
    connect(this, &QRhiWidget::renderFailed, this, [this] {
        if (failed) return;
        failed = true;
        QMessageBox::warning(this, "Preview", "Cannot create the Vulkan preview. Check the device and image size.");
    }, Qt::QueuedConnection);
    setAutoRenderTarget(false);
    setColorBufferFormat(TextureFormat::RGBA8);
}

void VulkanSurface::present(film::ImagePtr next) {
    result = std::move(next);
    setFixedColorBufferSize(result->m_extent.width, result->m_extent.height);
    dirty = true;
    update();
}

void VulkanSurface::releaseResources() {
    result.reset();
    dirty = true;
}

void VulkanSurface::render(QRhiCommandBuffer *cb) {
    if (!dirty || !result) return;
    if (rhi()->backend() != QRhi::Vulkan || colorTexture()->pixelSize() != fixedColorBufferSize()) {
        emit renderFailed();
        return;
    }
    cb->beginExternal();
    const auto *vk = static_cast<const QRhiVulkanNativeHandles *>(rhi()->nativeHandles());
    const auto cmd = static_cast<const QRhiVulkanCommandBufferNativeHandles *>(cb->nativeHandles())->commandBuffer;
    const auto output = colorTexture()->nativeTexture();
    const auto size = colorTexture()->pixelSize();
    const bool copied = copyPreview(cmd, vk->dev, *result, VkImage(output.object),
        {uint32_t(size.width()), uint32_t(size.height())}, VkImageLayout(output.layout));
    if (copied) colorTexture()->setNativeLayout(VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    cb->endExternal();
    if (!copied) {
        emit renderFailed();
        return;
    }
    dirty = false;
    failed = false;
}
