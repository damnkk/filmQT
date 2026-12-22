#pragma once
#include <vulkan/vulkan.h>

namespace film {
// Borrowed from Qt for this recording only. All images are single-level RGBA8 UNORM.
struct VulkanPreview {
    VkPhysicalDevice physicalDevice;
    VkDevice device;
    uint32_t queueFamily;
    VkCommandBuffer commands;
    VkImage source;
    VkImage preview;
    VkExtent2D extent;
    VkImageLayout previousLayout;
    VkImageLayout sourceLayout;

    // result must be on this device, same extent, TRANSFER_SRC_OPTIMAL and ready to read.
    void copyFrom(VkImage result) const;
};

struct RenderRequest;
// Qt submits commands. Leave source in TRANSFER_SRC and preview in SHADER_READ_ONLY.
void recordPreview(const RenderRequest &request, const VulkanPreview &target);
}
