#include "syntax/except.hh"
#include "ve/renderer.hh"
#include "ve/vma.hh"
#include "vulkan/vulkan.hpp"

#include <syntax/syntax.hh>
#include <vulkan/vulkan_core.h>

namespace qsr::ve {

// TODO: A depth attachment per frame in flight

auto Renderer::createDepthAttachment() -> void {
    const auto extent = swapchain_.extent();

    constexpr Arr depth_formats{
        vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint};

    auto depth_format = vk::Format::eUndefined;

    for (const auto format : depth_formats) {
        const auto properties = physicalDevice_.getFormatProperties(format);
        if (properties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eDepthStencilAttachment) {
            depth_format = format;
            break;
        }
    }

    if (depth_format == vk::Format::eUndefined)
        throw std::runtime_error{"No supported depth attachment format found"};

    vk::ImageCreateInfo imageCI{};
    imageCI.setImageType(vk::ImageType::e2D)
        .setFormat(depth_format)
        .setExtent({extent.width, extent.height, 1})
        .setMipLevels(1)
        .setArrayLayers(1)
        .setSamples(vk::SampleCountFlagBits::e1)
        .setTiling(vk::ImageTiling::eOptimal)
        .setUsage(vk::ImageUsageFlagBits::eDepthStencilAttachment)
        .setSharingMode(vk::SharingMode::eExclusive)
        .setInitialLayout(vk::ImageLayout::eUndefined);

    const auto& nativeImageCI = static_cast<const VkImageCreateInfo&>(imageCI);
    // This shouldn't exist. I don't know why I did it like this.
    const VmaAllocationCreateInfo allocationCI = [] {
        VmaAllocationCreateInfo info{};
        info.usage = VMA_MEMORY_USAGE_AUTO;
        info.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        return info;
    }();

    VkImage rawImage = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;

    // Fuck this function call
    const auto result = vmaCreateImage(allocator_.get(), &nativeImageCI, &allocationCI, &rawImage,
                                       &allocation, nullptr);
    if (result != VK_SUCCESS) {
        throw RuntimeError("Quasar: vmaCreateImage failed with VkResult {}",
                           static_cast<i32>(result));
    }

    auto aspectMask = vk::ImageAspectFlags{vk::ImageAspectFlagBits::eDepth};

    if (depth_format == vk::Format::eD32SfloatS8Uint ||
        depth_format == vk::Format::eD24UnormS8Uint) {
        aspectMask |= vk::ImageAspectFlagBits::eStencil;
    }

    auto attachment = QDepthAttachment{};

    attachment.format = depth_format;
    attachment.extent = extent;
    attachment.image = VmaImageOwner{rawImage, VmaImageDeleter{allocator_.get(), allocation}};

    vk::ImageViewCreateInfo view_ci{};

    view_ci.setImage(vk::Image{rawImage})
        .setViewType(vk::ImageViewType::e2D)
        .setFormat(depth_format)
        .setSubresourceRange({aspectMask, 0, 1, 0, 1});

    attachment.view = vk::raii::ImageView{device_, view_ci};

    depthAttachment_ = std::move(attachment);
}

auto Renderer::recreateDepthAttachment() -> void {
    depthAttachment_.view = nullptr;
    depthAttachment_.image.reset();
    createDepthAttachment();
}

}; // namespace qsr::ve
