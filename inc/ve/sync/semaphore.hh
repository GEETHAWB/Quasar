#pragma once

#include <syntax/syntax.hh>
#include <vulkan/vulkan_raii.hpp>

namespace qsr::ve {
struct QQueueTimeline final {
    vk::raii::Semaphore semaphore{nullptr};
    u64 value{0};

    auto create(const vk::raii::Device& device) -> void;

    must_use auto next() noexcept -> u64 {
        return ++value;
    }

    auto wait(const vk::raii::Device& device, u64 target) const -> void;
};

struct QFrameSync final {
    vk::raii::Semaphore imageAvailable{nullptr};
    u64 timelineValue{0};
};

struct QSemaphoreContext final {
    QQueueTimeline graphics{};
    Arr<QFrameSync, framesInFlight> frames{};
    Vec<vk::raii::Semaphore> presentReady{}; // one per swapchain image

    auto create(const vk::raii::Device& device, u32 image_count) -> void;
    auto createPresentReady(const vk::raii::Device& device, u32 image_count) -> void;
};

} // namespace qsr::ve
