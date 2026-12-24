#include "ve/sync/semaphore.hh"

#include "syntax/except.hh"
#include "ve/renderer.hh"

#include <limits>
#include <syntax/syntax.hh>

namespace qsr::ve {

auto QQueueTimeline::create(const vk::raii::Device& device) -> void {
    vk::StructureChain<vk::SemaphoreCreateInfo, vk::SemaphoreTypeCreateInfo> chain{
        {}, {vk::SemaphoreType::eTimeline, 0}};

    semaphore = vk::raii::Semaphore{device, chain.get<vk::SemaphoreCreateInfo>()};

    value = 0;
}

auto QQueueTimeline::wait(const vk::raii::Device& device, u64 target) const -> void {
    vk::SemaphoreWaitInfo info{{}, *semaphore, target};

    if (auto result = device.waitSemaphores(info, std::numeric_limits<u64>::max());
        result != vk::Result::eSuccess) {
        throw RuntimeError("Quasar: Failed to wait for semaphores");
    }
}

auto QSemaphoreContext::create(const vk::raii::Device& device, u32 image_count) -> void {
    graphics.create(device);

    for (auto& frame : frames) {
        frame.imageAvailable = vk::raii::Semaphore(device, vk::SemaphoreCreateInfo{});
        frame.timelineValue = 0;
    }

    createPresentReady(device, image_count);
}

auto QSemaphoreContext::createPresentReady(const vk::raii::Device& device, u32 image_count)
    -> void {
    presentReady.clear();

    presentReady.reserve(image_count);

    for (u32 i = 0; i < image_count; ++i) {
        presentReady.emplace_back(device, vk::SemaphoreCreateInfo{});
    }
}

auto Renderer::createSemaphoreContext() -> void {
    const auto imageCount = static_cast<u32>(swapchain_.images().size());

    QSemaphoreContext context{};

    context.create(device_, imageCount);

    semaphoreContext_ = std::move(context);

    ::qlog("Created semaphores", ::LogLevel::Info);
}
}; // namespace qsr::ve
