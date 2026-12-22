#include "VulkanPreview.h"
#include "Renderer.h"

namespace film {
namespace {
void transition(VkCommandBuffer cb, VkImage image, VkImageLayout before, VkImageLayout after,
                VkPipelineStageFlags srcStage, VkAccessFlags srcAccess,
                VkPipelineStageFlags dstStage, VkAccessFlags dstAccess) {
    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.srcAccessMask = srcAccess;
    barrier.dstAccessMask = dstAccess;
    barrier.oldLayout = before;
    barrier.newLayout = after;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cb, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}
}

void VulkanPreview::copyFrom(VkImage result) const {
    const bool sampled = previousLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    const bool fresh = previousLayout == VK_IMAGE_LAYOUT_UNDEFINED ||
                       previousLayout == VK_IMAGE_LAYOUT_PREINITIALIZED;
    const auto stage = sampled ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    const auto access = sampled ? VK_ACCESS_SHADER_READ_BIT : VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
    transition(commands, preview, previousLayout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
               fresh ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : stage,
               fresh ? 0 : access,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkImageCopy region{};
    region.srcSubresource = region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.extent = {extent.width, extent.height, 1};
    vkCmdCopyImage(commands, result, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   preview, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    transition(commands, preview, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
               VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_ACCESS_SHADER_READ_BIT);
}

void recordPreview(const RenderRequest &request, const VulkanPreview &target) {
    if (target.sourceLayout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL) {
        transition(target.commands, target.source, target.sourceLayout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
    }
    // Record film passes with request.parameters here. Return source to TRANSFER_SRC_OPTIMAL.
    // Once the final RGBA8 result is ready for transfer reads, pass its handle to copyFrom.
    target.copyFrom(target.source);
}
}
