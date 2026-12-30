#include "ve/queue.hh"
#include "ve/renderer.hh"
#include "vulkan/vulkan.hpp"

#include <vulkan/vulkan_raii.hpp>

namespace qsr::ve {

auto Renderer::createTracyContext() -> void {
    vk::raii::CommandPool tracy_command_pool{
        device_, vk::CommandPoolCreateInfo{
                     vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
                     queueFamilyIndices_.graphics.value(), nullptr}};

    auto command_buffers = device_.allocateCommandBuffers(
        vk::CommandBufferAllocateInfo{*tracy_command_pool, vk::CommandBufferLevel::ePrimary, 1});

    const auto& tracy_command_buffer = command_buffers.front();

    gpuContext_ = TracyVkContext(
        static_cast<VkPhysicalDevice>(*physicalDevice_), static_cast<VkDevice>(*device_),
        static_cast<VkQueue>(*graphicsQueue_), static_cast<VkCommandBuffer>(*tracy_command_buffer));

    ::qlog("Started Tracy GPU profiling service", ::LogLevel::Info);
}
} // namespace qsr::ve
