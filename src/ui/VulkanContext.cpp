#include "VulkanSurface.h"
#include "engine/Engine.h"
#include <QBackingStore>
#include <QMessageBox>
#include <QVulkanInstance>
#include <qpa/qplatformbackingstore.h>
#include <rhi/qrhi_platform.h>
#include <stdexcept>

bool initializeVulkanEngine(QWidget &window) {
    try {
        auto *store = window.backingStore();
        auto *rhi = store && window.windowHandle() ? store->handle()->rhi(window.windowHandle()) : nullptr;
        if (!rhi || rhi->backend() != QRhi::Vulkan)
            throw std::runtime_error("The window has no Vulkan device");
        const auto *vk = static_cast<const QRhiVulkanNativeHandles *>(rhi->nativeHandles());
        auto &engine = film::Engine::instance();
        engine.initialize(vk->inst->vkInstance(), vk->physDev, vk->dev, vk->gfxQueue, vk->gfxQueueFamilyIdx);
        rhi->addCleanupCallback(&engine, [](QRhi *) { film::Engine::instance().shutdown(); });
        return true;
    } catch (const std::exception &e) {
        QMessageBox::warning(&window, "Vulkan", QString::fromUtf8(e.what()));
        return false;
    }
}
