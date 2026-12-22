#pragma once
#include "Image.h"
#include "VulkanImage.h"
#include <array>
#include <vector>

namespace film {
struct Parameters;

// One Qt device and a single graphics+compute queue. Called on the GUI thread.
class Engine {
public:
    static Engine &instance();
    Engine(const Engine &) = delete;
    Engine &operator=(const Engine &) = delete;
    ~Engine();

    void initialize(VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device,
                    VkQueue queue, uint32_t queueFamily);
    void shutdown();

    enum class Trigger { Open, Edit, Preview };
    // Only Open supplies a path. False means the existing preview stays unchanged.
    bool dispatchCompute(const Parameters &parameters, Trigger trigger, const std::string &path = {});
    ImagePtr getResultImage() const;

    ImagePtr createImage(VkExtent2D extent, VkFormat format = VK_FORMAT_R8G8B8A8_UNORM,
                         VkImageUsageFlags usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                                                   VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                         VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
    void destroyImage(ImagePtr &image);

protected:
    ImagePtr pass1(const ImagePtr &input, const Parameters &parameters);
    ImagePtr pass2(const ImagePtr &input, const Parameters &parameters);
    ImagePtr pass3(const ImagePtr &input, const Parameters &parameters);

private:
    Engine() = default;
    ImagePtr m_resultImage;
    ImagePtr m_inputImage;

    VkDevice m_device = VK_NULL_HANDLE;
    VkInstance m_instance = VK_NULL_HANDLE;
    VkPhysicalDevice m_physicalDevice = VK_NULL_HANDLE;
    enum queueType : int8_t { Graphics, Compute, Transfer };
    std::array<VkQueue, 3> m_queues{};
    VkCommandPool m_commandPool = VK_NULL_HANDLE;
    VkCommandBuffer m_commandBuffer = VK_NULL_HANDLE;
    VkFence m_fence = VK_NULL_HANDLE;
    std::vector<std::weak_ptr<Image>> m_images;
    std::vector<ImagePtr> m_inFlight;
    bool m_recording = false;

    struct Staging {
        VkDevice device;
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        ~Staging();
    };
    ImagePtr upload(const DecodedImage &source, Staging &staging);
    uint32_t memoryType(uint32_t bits, VkMemoryPropertyFlags flags) const;
    void beginCommands();
    void submitAndWait();
};
}
