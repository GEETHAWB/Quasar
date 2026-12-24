#include "ve/sync/command.hh"

#include "ve/renderer.hh"

#include <syntax/syntax.hh>

namespace qsr::ve {

auto QFrameCommands::create(const vk::raii::Device& device, u32 queue_family_index) -> void {
    pool = vk::raii::CommandPool{
        device, {vk::CommandPoolCreateFlagBits::eTransient, queue_family_index}};

    vk::raii::CommandBuffers buffers{device, {*pool, vk::CommandBufferLevel::ePrimary, 1}};

    primary = std::move(buffers.front());
}

auto QFrameCommands::begin() -> vk::raii::CommandBuffer& {
    pool.reset();

    primary.begin({vk::CommandBufferUsageFlagBits::eOneTimeSubmit});

    return primary;
}

auto QCommandContext::create(const vk::raii::Device& device, u32 queue_family_index) -> void {
    for (auto& frame : frames)
        frame.create(device, queue_family_index);

    ::qlog("Created Command Context", ::LogLevel::Info);
}

auto Renderer::createCommandObjects() -> void {
    QCommandContext context{};

    // If we got this far in, the graphics queue better have a value.
    context.create(device_, queueFamilyIndices_.graphics.value());

    commandContext_ = std::move(context);
}

}; // namespace qsr::ve
