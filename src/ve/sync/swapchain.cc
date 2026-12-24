#include "syntax/except.hh"
#include "syntax/types.hh"
#include "ve/renderer.hh"
#include "vulkan/vulkan.hpp"

#include <SDL_vulkan.h>

namespace {

must_use auto chooseSurfaceFormat(const qsr::Vec<vk::SurfaceFormatKHR>& formats)
    -> vk::SurfaceFormatKHR {
    constexpr vk::SurfaceFormatKHR preferred{
        vk::Format::eB8G8R8A8Srgb, vk::ColorSpaceKHR::eSrgbNonlinear};

    // At least one format is guaranteed to work so dw about anything being invalid
    for (const auto& format : formats) {
        if (format == preferred)
            return format;
    }

    return formats.front();
}

must_use auto choosePresentMode(const qsr::Vec<vk::PresentModeKHR>& modes) -> vk::PresentModeKHR {
    constexpr auto preferred = vk::PresentModeKHR::eMailbox;

    // FIFO is guaranteed so if we can't find mailbox we fall back to it
    return std::ranges::find(modes, preferred) != modes.end() ? preferred
                                                              : vk::PresentModeKHR::eFifo;
}

must_use auto chooseExtent(const vk::SurfaceCapabilitiesKHR& capabilities,
                           const qsr::sdl::Window& window) -> qsr::Option<vk::Extent2D> {
    using namespace qsr;

    if (capabilities.currentExtent.width != std::numeric_limits<u32>::max()) {
        if (capabilities.currentExtent.width == 0 || capabilities.currentExtent.height == 0)
            return std::nullopt;

        return capabilities.currentExtent;
    }

    int width = 0, height = 0;

    SDL_Vulkan_GetDrawableSize(window.nativeHandle(), &width, &height);

    if (width <= 0 || height <= 0)
        return std::nullopt;

    return vk::Extent2D{
        std::clamp(static_cast<u32>(width), capabilities.minImageExtent.width,
                   capabilities.maxImageExtent.width),
        std::clamp(static_cast<u32>(height), capabilities.minImageExtent.height,
                   capabilities.maxImageExtent.height)};
}

must_use auto chooseCompositeAlpha(const vk::SurfaceCapabilitiesKHR& capabilities)
    -> vk::CompositeAlphaFlagBitsKHR {
    constexpr std::array candidates{
        vk::CompositeAlphaFlagBitsKHR::eOpaque,
        vk::CompositeAlphaFlagBitsKHR::ePreMultiplied,
        vk::CompositeAlphaFlagBitsKHR::ePostMultiplied,
        vk::CompositeAlphaFlagBitsKHR::eInherit,
    };

    for (const auto candidate : candidates) {
        if (capabilities.supportedCompositeAlpha & candidate)
            return candidate;
    }

    throw qsr::RuntimeError("No supported composite alpha mode");
}

}; // namespace

namespace qsr::ve {

auto QSwapchain::create(const vk::raii::Device& device,
                        const ::vk::raii::PhysicalDevice physical_device,
                        const vk::raii::SurfaceKHR& surface, const sdl::Window& window) -> void {
    const auto capabilities = physical_device.getSurfaceCapabilitiesKHR(*surface);

    surfaceFormat_ = ::chooseSurfaceFormat(physical_device.getSurfaceFormatsKHR(*surface));

    presentMode_ = ::choosePresentMode(physical_device.getSurfacePresentModesKHR(*surface));

    extent_ = ::chooseExtent(capabilities, window).value();

    u32 image_count = capabilities.minImageCount + 1;

    if (capabilities.maxImageCount > 0)
        image_count = std::min(image_count, capabilities.maxImageCount);

    if (!(capabilities.supportedUsageFlags & vk::ImageUsageFlagBits::eColorAttachment)) {
        throw RuntimeError("Surface does not support color attachments");
    }

    vk::SwapchainCreateInfoKHR swapchain_ci{
        {},
        *surface,
        image_count,
        surfaceFormat_.format,
        surfaceFormat_.colorSpace,
        extent_,
        1,
        vk::ImageUsageFlagBits::eColorAttachment,
        vk::SharingMode::eExclusive,
        {},
        capabilities.currentTransform,
        ::chooseCompositeAlpha(capabilities),
        presentMode_,
        vk::True,
        *swapchain_};

    vk::raii::SwapchainKHR next{device, swapchain_ci};

    views_.clear();
    swapchain_ = std::move(next);
    images_ = swapchain_.getImages();
    views_.reserve(images_.size());

    for (const vk::Image img : images_) {
        views_.emplace_back(device, vk::ImageViewCreateInfo{
                                        {},
                                        img,
                                        vk::ImageViewType::e2D,
                                        surfaceFormat_.format,
                                        {},
                                        {vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1}});
    }
}

auto Renderer::createSwapchain() -> void {
    swapchain_.create(device_, physicalDevice_, surface_, window_);
}

auto Renderer::recreateSwapchain() -> void {
    // Make sure the current swapchain isn't in use.
    device_.waitIdle();

    swapchain_.clearViews();

    createSwapchain();
}

} // namespace qsr::ve
