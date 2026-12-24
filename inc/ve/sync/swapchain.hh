#pragma once

#include "window.hh"

#include <SDL_vulkan.h>
#include <syntax/syntax.hh>
#include <vulkan/vulkan_raii.hpp>

namespace qsr::ve {

class QSwapchain final {
public:
    auto create(const vk::raii::Device& device, const ::vk::raii::PhysicalDevice physical_device,
                const vk::raii::SurfaceKHR& surface, const sdl::Window& window) -> void;

    must_use auto handle() noexcept -> vk::raii::SwapchainKHR& {
        return swapchain_;
    }
    must_use auto images() const noexcept -> Vec<vk::Image> {
        return images_;
    }
    must_use auto image(u32 i) const noexcept -> vk::Image {
        return images_[i];
    }
    must_use auto view(u32 i) const noexcept -> vk::ImageView {
        return *views_[i];
    }
    must_use auto imageCount() const noexcept -> u32 {
        return static_cast<u32>(images_.size());
    }
    must_use auto format() const noexcept -> vk::Format {
        return surfaceFormat_.format;
    }
    must_use auto extent() const noexcept -> vk::Extent2D {
        return extent_;
    }
    auto clearViews() -> void {
        views_.clear();
    }

private:
    vk::raii::SwapchainKHR swapchain_{nullptr};
    Vec<vk::Image> images_{};
    Vec<vk::raii::ImageView> views_{};
    vk::SurfaceFormatKHR surfaceFormat_{};
    vk::Extent2D extent_{};
    vk::PresentModeKHR presentMode_{};
};

}; // namespace qsr::ve
