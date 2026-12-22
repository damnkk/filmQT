#include "Engine.h"
#include "Parameters.h"
#include <algorithm>
#include <stdexcept>

namespace film {
Engine &Engine::instance() {
    static Engine engine;
    return engine;
}

ImagePtr Engine::getResultImage() const { return m_resultImage; }

bool Engine::dispatchCompute(const Parameters &parameters, Trigger trigger, const std::string &path) {
    if (trigger == Trigger::Edit && !parameters.simulation.auto_preview) return false;
    if (trigger != Trigger::Open && !m_inputImage) return false;
    if (!m_device) throw std::runtime_error("Vulkan engine is not initialized");

    Staging staging{m_device};
    beginCommands();
    auto input = trigger == Trigger::Open ? upload(loadImage(path), staging) : m_inputImage;
    auto first = pass1(input, parameters);
    auto second = pass2(first, parameters);
    auto result = pass3(second, parameters);
    if (!result || !result->m_image || result->m_device != m_device ||
        result->m_format != VK_FORMAT_R8G8B8A8_UNORM || result->m_flags != VK_IMAGE_ASPECT_COLOR_BIT ||
        result->m_currentLayout == VK_IMAGE_LAYOUT_UNDEFINED || !(result->m_usage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT))
        throw std::runtime_error("Final pass must return a transfer-readable RGBA8 UNORM image");

    submitAndWait();
    m_inputImage = std::move(input);
    m_resultImage = std::move(result);
    return true;
}

// Record commands into m_commandBuffer. Use Image::transition before each new use.
// Until implemented, each pass forwards its input without allocating or copying.
ImagePtr Engine::pass1(const ImagePtr &input, const Parameters &parameters) {
    return input;
}

ImagePtr Engine::pass2(const ImagePtr &input, const Parameters &parameters) {
    return input;
}

ImagePtr Engine::pass3(const ImagePtr &input, const Parameters &parameters) {
    return input;
}

namespace {
void check(VkResult result, const char *operation) {
    if (result != VK_SUCCESS)
        throw std::runtime_error(std::string(operation) + " failed (" + std::to_string(result) + ")");
}

void release(Image &image) {
    if (!image.m_device) return;
    vkDestroyImageView(image.m_device, image.m_view, nullptr);
    vkDestroyImage(image.m_device, image.m_image, nullptr);
    vkFreeMemory(image.m_device, image.m_memory, nullptr);
    image.m_device = VK_NULL_HANDLE;
    image.m_image = VK_NULL_HANDLE;
    image.m_view = VK_NULL_HANDLE;
    image.m_memory = VK_NULL_HANDLE;
}
} // namespace

Engine::Staging::~Staging() {
    if (buffer) vkDestroyBuffer(device, buffer, nullptr);
    if (memory) vkFreeMemory(device, memory, nullptr);
}

void Image::transition(VkCommandBuffer cmd, VkImageLayout layout,
                       VkPipelineStageFlags stage, VkAccessFlags access) {
    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.srcAccessMask = m_access;
    barrier.dstAccessMask = access;
    barrier.oldLayout = m_currentLayout;
    barrier.newLayout = layout;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = m_image;
    barrier.subresourceRange = {m_flags, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cmd, m_stage, stage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    m_currentLayout = layout;
    m_stage = stage;
    m_access = access;
}

Engine::~Engine() { shutdown(); }

void Engine::initialize(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device,
                        VkQueue queue, uint32_t queueFamily) {
    if (m_device) throw std::runtime_error("Engine already initialized");
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, families.data());
    if (queueFamily >= count || !(families[queueFamily].queueFlags & VK_QUEUE_COMPUTE_BIT))
        throw std::runtime_error("Qt graphics queue does not support compute");

    m_device = device;
    m_instance = instance;
    m_physicalDevice = physicalDevice;
    m_queues.fill(queue);
    try {
        VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pool.queueFamilyIndex = queueFamily;
        check(vkCreateCommandPool(device, &pool, nullptr, &m_commandPool), "vkCreateCommandPool");
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool = m_commandPool;
        alloc.commandBufferCount = 1;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        check(vkAllocateCommandBuffers(device, &alloc, &m_commandBuffer), "vkAllocateCommandBuffers");
        VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        check(vkCreateFence(device, &fence, nullptr, &m_fence), "vkCreateFence");
    } catch (...) {
        shutdown();
        throw;
    }
}

void Engine::shutdown() {
    if (!m_device) return;
    vkQueueWaitIdle(m_queues[Graphics]);
    vkDestroyCommandPool(m_device, m_commandPool, nullptr);
    vkDestroyFence(m_device, m_fence, nullptr);
    for (auto &weak : m_images)
        if (auto image = weak.lock()) release(*image);
    m_images.clear();
    m_inFlight.clear();
    m_recording = false;
    m_resultImage.reset();
    m_inputImage.reset();
    m_commandPool = VK_NULL_HANDLE;
    m_commandBuffer = VK_NULL_HANDLE;
    m_fence = VK_NULL_HANDLE;
    m_queues.fill(VK_NULL_HANDLE);
    m_device = VK_NULL_HANDLE;
    m_physicalDevice = VK_NULL_HANDLE;
    m_instance = VK_NULL_HANDLE;
}

void Engine::beginCommands() {
    check(vkResetCommandPool(m_device, m_commandPool, 0), "vkResetCommandPool");
    m_inFlight.clear();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    check(vkBeginCommandBuffer(m_commandBuffer, &begin), "vkBeginCommandBuffer");
    m_recording = true;
}

void Engine::submitAndWait() {
    m_recording = false;
    check(vkEndCommandBuffer(m_commandBuffer), "vkEndCommandBuffer");
    check(vkResetFences(m_device, 1, &m_fence), "vkResetFences");
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &m_commandBuffer;
    check(vkQueueSubmit(m_queues[Compute], 1, &submit, m_fence), "vkQueueSubmit");
    check(vkWaitForFences(m_device, 1, &m_fence, VK_TRUE, UINT64_MAX), "vkWaitForFences");
    m_inFlight.clear();
}

uint32_t Engine::memoryType(uint32_t bits, VkMemoryPropertyFlags flags) const {
    VkPhysicalDeviceMemoryProperties properties;
    vkGetPhysicalDeviceMemoryProperties(m_physicalDevice, &properties);
    for (uint32_t i = 0; i < properties.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (properties.memoryTypes[i].propertyFlags & flags) == flags)
            return i;
    throw std::runtime_error("No suitable Vulkan memory type");
}

ImagePtr Engine::createImage(VkExtent2D extent, VkFormat format, VkImageUsageFlags usage,
                             VkImageAspectFlags aspect) {
    if (!m_device || !extent.width || !extent.height)
        throw std::runtime_error("Invalid device or image dimensions");
    ImagePtr image(new Image, [](Image *p) { release(*p); delete p; });
    image->m_device = m_device;
    image->m_extent = extent;
    image->m_format = format;
    image->m_usage = usage;
    image->m_flags = aspect;
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = format;
    info.extent = {extent.width, extent.height, 1};
    info.mipLevels = info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = usage;
    check(vkCreateImage(m_device, &info, nullptr, &image->m_image), "vkCreateImage");

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(m_device, image->m_image, &req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = memoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    check(vkAllocateMemory(m_device, &alloc, nullptr, &image->m_memory), "vkAllocateMemory");
    check(vkBindImageMemory(m_device, image->m_image, image->m_memory, 0), "vkBindImageMemory");

    if (usage & (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT |
                 VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)) {
        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = image->m_image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = format;
        view.subresourceRange = {aspect, 0, 1, 0, 1};
        check(vkCreateImageView(m_device, &view, nullptr, &image->m_view), "vkCreateImageView");
    }
    m_images.erase(std::remove_if(m_images.begin(), m_images.end(),
        [](const auto &weak) { return weak.expired(); }), m_images.end());
    m_images.push_back(image);
    if (m_recording) m_inFlight.push_back(image);
    return image;
}

void Engine::destroyImage(ImagePtr &image) {
    if (image && m_recording) m_inFlight.push_back(image);
    image.reset();
}

ImagePtr Engine::upload(const DecodedImage &source, Staging &staging) {
    const size_t channels = source.format == PixelFormat::Gray8 ? 1 : 3;
    if (source.width <= 0 || source.height <= 0 ||
        source.rowBytes < size_t(source.width) * channels ||
        source.rowBytes > source.pixels.size() / source.height)
        throw std::runtime_error("Invalid source image");
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(m_physicalDevice, &properties);
    if (uint32_t(std::max(source.width, source.height)) > properties.limits.maxImageDimension2D)
        throw std::runtime_error("Image exceeds Vulkan texture size limit");
    VkExtent2D extent{uint32_t(source.width), uint32_t(source.height)};
    auto image = createImage(extent);
    VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    buffer.size = VkDeviceSize(extent.width) * extent.height * 4;
    buffer.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    check(vkCreateBuffer(m_device, &buffer, nullptr, &staging.buffer), "vkCreateBuffer");
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(m_device, staging.buffer, &req);
    VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = memoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                          VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    check(vkAllocateMemory(m_device, &alloc, nullptr, &staging.memory), "vkAllocateMemory");
    check(vkBindBufferMemory(m_device, staging.buffer, staging.memory, 0), "vkBindBufferMemory");
    void *mapped = nullptr;
    check(vkMapMemory(m_device, staging.memory, 0, buffer.size, 0, &mapped), "vkMapMemory");
    auto *dst = static_cast<uint8_t *>(mapped);
    const bool gray = source.format == PixelFormat::Gray8;
    for (int y = 0; y < source.height; ++y) {
        auto *src = source.pixels.data() + y * source.rowBytes;
        for (int x = 0; x < source.width; ++x) {
            *dst++ = src[0];
            *dst++ = src[gray ? 0 : 1];
            *dst++ = src[gray ? 0 : 2];
            *dst++ = 255;
            src += gray ? 1 : 3;
        }
    }
    vkUnmapMemory(m_device, staging.memory);

    image->transition(m_commandBuffer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                      VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_WRITE_BIT);
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    region.imageExtent = {extent.width, extent.height, 1};
    vkCmdCopyBufferToImage(m_commandBuffer, staging.buffer, image->m_image, image->m_currentLayout, 1, &region);
    return image;
}
}
