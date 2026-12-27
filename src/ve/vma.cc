#define VMA_IMPLEMENTATION

#include "ve/vma.hh"

#include "ve/renderer.hh"

#include <syntax/syntax.hh>

namespace qsr::ve {

auto Renderer::createAllocator() -> void {
    if (allocator_) {
        throw LogicError("Quasar: VMA allocator has already been initialized");
    }

    VmaAllocatorCreateInfo vmaCI{};
    vmaCI.instance = static_cast<VkInstance>(*instance_);
    vmaCI.physicalDevice = static_cast<VkPhysicalDevice>(*physicalDevice_);
    vmaCI.device = static_cast<VkDevice>(*device_);
    vmaCI.vulkanApiVersion = apiVersion_;

    VmaAllocator rawAllocator{};

    if (const auto result = vmaCreateAllocator(&vmaCI, &rawAllocator); result != VK_SUCCESS) {
        throw RuntimeError("Quasar: Failed to create VMA allocator {}", static_cast<i32>(result));
    }

    allocator_.reset(rawAllocator);

    ::qlog("VMA initialized", ::LogLevel::Info);
}

}; // namespace qsr::ve
