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

auto Renderer::waitIdle() const -> void {
    device_.waitIdle();
}

auto Renderer::resizeWindow() -> void {
    recreateSwapchain();
}
