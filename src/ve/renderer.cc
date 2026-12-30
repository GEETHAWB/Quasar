#include "ve/renderer.hh"

#include <chrono>
#include <syntax/syntax.hh>

using namespace qsr::ve;

auto Renderer::init() -> void {
    auto start = std::chrono::steady_clock::now();

    createInstance();
    createDebugMessenger();
    createSurface();
    createPhysicalDevice();
    createQueueFamilies();
    createLogicalDevice();
    createTracyContext();
    createAllocator();
    createSwapchain();
    createDepthAttachment();
    createGraphicsPipeline();
    createSemaphoreContext();
    createCommandObjects();

    ::qlog(std::format("Initialized Rendering Engine in {} ms",
                       ::elapsed(start, std::chrono::steady_clock::now(), ::Time::Millis)),
           ::LogLevel::Success);
}

auto Renderer::shutdown() const -> void {
    // Gotta make sure we don't destroy all those precious RAII resources!!
    device_.waitIdle();

    TracyVkDestroy(gpuContext_);
}

auto Renderer::resizeWindow() -> void {
    recreateSwapchain();
}
