#pragma once

#include "depth.hh"
#include "queue.hh"
#include "sync/swapchain.hh"
#include "ve/camera.hh"
#include "ve/object.hh"
#include "ve/sync/command.hh"
#include "ve/sync/semaphore.hh"
#include "vma.hh"
#include "window.hh"

#include <tracy/TracyVulkan.hpp>
#include <vulkan/vulkan_raii.hpp>

using namespace vk::raii;

namespace qsr::ve {
class Renderer final {
public:
    auto init() -> void;

    explicit Renderer(sdl::Window& window) : window_{window} {
        init();
    };
    ~Renderer() = default;

    auto drawFrame(const Vec<ve::Object>& objects, const Camera& camera) -> void;
    auto resizeWindow() -> void;
    auto shutdown() const -> void;

    must_use auto allocator() const noexcept -> VmaAllocator {
        return allocator_.get();
    }

private:
    auto createInstance() -> void;
    auto createPhysicalDevice() -> void;
    auto createSurface() -> void;
    auto createQueueFamilies() -> void;
    auto createDebugMessenger() -> void;
    auto createLogicalDevice() -> void;
    auto createSwapchain() -> void;
    auto createAllocator() -> void;
    auto createDepthAttachment() -> void;
    auto createSemaphoreContext() -> void;
    auto createCommandObjects() -> void;
    auto createGraphicsPipeline() -> void;
    auto createTracyContext() -> void;

    auto recreateDepthAttachment() -> void;
    auto recreateSwapchain() -> void;
    inline auto recordCommandBuffer(u32 image_index, const Vec<ve::Object>& objects,
                                    const Camera& camera) -> vk::CommandBuffer;

    u32 apiVersion_;

    const sdl::Window& window_;
    Context context_;
    Instance instance_{nullptr};
    DebugUtilsMessengerEXT debugMessenger_{nullptr};
    SurfaceKHR surface_{nullptr};
    PhysicalDevice physicalDevice_{nullptr};
    Device device_{nullptr};
    DescriptorSetLayout cameraSetLayout_{nullptr};
    PipelineLayout pipelineLayout_{nullptr};
    Pipeline pipeline_{nullptr};
    QSwapchain swapchain_{};
    VmaAllocatorOwner allocator_{};
    Queue graphicsQueue_{nullptr};
    Queue computeQueue_{nullptr};
    QDepthAttachment depthAttachment_{};
    QSemaphoreContext semaphoreContext_{};
    QCommandContext commandContext_{};
    QueueFamilyIndices queueFamilyIndices_{};

    TracyVkCtx gpuContext_{};

    u32 currentFrame_{0};
};

}; // namespace qsr::ve
