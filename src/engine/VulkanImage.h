#pragma once
#include <vulkan/vulkan.h>
#include <memory>

namespace film {
// A single mip and layer. Copies of ImagePtr share both allocation and access state.
struct Image {
    VkImage m_image = VK_NULL_HANDLE;
    VkImageLayout m_currentLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VkImageUsageFlags m_usage = 0;
    VkImageAspectFlags m_flags = VK_IMAGE_ASPECT_COLOR_BIT;
    VkImageView m_view = VK_NULL_HANDLE;
    VkDeviceMemory m_memory = VK_NULL_HANDLE;
    VkDevice m_device = VK_NULL_HANDLE;
    VkExtent2D m_extent{};
    VkFormat m_format = VK_FORMAT_UNDEFINED;
    VkPipelineStageFlags m_stage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    VkAccessFlags m_access = 0;

    Image() = default;
    Image(const Image &) = delete;
    Image &operator=(const Image &) = delete;

    void transition(VkCommandBuffer cmd, VkImageLayout layout,
                    VkPipelineStageFlags stage, VkAccessFlags access);
};
using ImagePtr = std::shared_ptr<Image>;
}
