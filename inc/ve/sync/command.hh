#pragma once

#include "syntax/types.hh"

#include <syntax/syntax.hh>
#include <vulkan/vulkan_raii.hpp>

namespace qsr::ve {

struct QFrameCommands final {
    vk::raii::CommandPool pool{nullptr};
    vk::raii::CommandBuffer primary{nullptr};

    auto create(const vk::raii::Device& device, u32 queue_family_index) -> void;
    must_use auto begin() -> vk::raii::CommandBuffer&;
};

struct QCommandContext final {
    Arr<QFrameCommands, framesInFlight> frames{};

    auto create(const vk::raii::Device& device, u32 queue_family_index) -> void;
};

} // namespace qsr::ve
