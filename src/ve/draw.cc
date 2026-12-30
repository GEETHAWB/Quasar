#include "ve/object.hh"
#include "ve/push_constants.hh"
#include "ve/renderer.hh"
#include "vulkan/vulkan.hpp"

#include <cassert>
#include <limits>
#include <tracy/Tracy.hpp>
#include <vulkan/vulkan.hpp>

namespace {

auto transitionImage(vk::raii::CommandBuffer& cmdbuf, vk::Image image, vk::ImageLayout from,
                     vk::ImageLayout to, vk::PipelineStageFlags2 src_stage,
                     vk::AccessFlags2 src_access, vk::PipelineStageFlags2 dst_stage,
                     vk::AccessFlags2 dst_access,
                     vk::ImageAspectFlags aspect = vk::ImageAspectFlagBits::eColor) {
    vk::ImageMemoryBarrier2 barrier{};

    barrier.srcStageMask = src_stage;
    barrier.srcAccessMask = src_access;
    barrier.dstStageMask = dst_stage;
    barrier.dstAccessMask = dst_access;
    barrier.oldLayout = from;
    barrier.newLayout = to;
    barrier.srcQueueFamilyIndex = vk::QueueFamilyIgnored;
    barrier.dstQueueFamilyIndex = vk::QueueFamilyIgnored;
    barrier.image = image;

    barrier.subresourceRange.aspectMask = aspect;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    vk::DependencyInfo dependency{};
    dependency.imageMemoryBarrierCount = 1;
    dependency.pImageMemoryBarriers = &barrier;

    cmdbuf.pipelineBarrier2(dependency);
}

} // namespace

namespace qsr::ve {

auto Renderer::recordCommandBuffer(u32 image_index, const Vec<ve::Object>& objects,
                                   const Camera& camera) -> vk::CommandBuffer {
    ZoneScopedN("Recording Command Buffers");

    auto& cmdbuf = commandContext_.frames[currentFrame_].begin();

    const vk::Image image = swapchain_.image(image_index);
    const vk::ImageView view = swapchain_.view(image_index);
    const vk::Extent2D extent = swapchain_.extent();

    ::transitionImage(cmdbuf, image, vk::ImageLayout::eUndefined,
                      vk::ImageLayout::eColorAttachmentOptimal,
                      vk::PipelineStageFlagBits2::eColorAttachmentOutput, {},
                      vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                      vk::AccessFlagBits2::eColorAttachmentWrite);

    const auto depth_stages = vk::PipelineStageFlagBits2::eEarlyFragmentTests |
                              vk::PipelineStageFlagBits2::eLateFragmentTests;

    ::transitionImage(cmdbuf, depthAttachment_.image.get(), vk::ImageLayout::eUndefined,
                      vk::ImageLayout::eDepthAttachmentOptimal, depth_stages,
                      vk::AccessFlagBits2::eDepthStencilAttachmentWrite, depth_stages,
                      vk::AccessFlagBits2::eDepthStencilAttachmentRead |
                          vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
                      vk::ImageAspectFlagBits::eDepth);

    // Color Attachment
    vk::RenderingAttachmentInfo color{};
    color.imageView = view;
    color.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
    color.loadOp = vk::AttachmentLoadOp::eClear;
    color.storeOp = vk::AttachmentStoreOp::eStore;
    color.clearValue = vk::ClearValue(vk::ClearColorValue(Arr{0.f, 0.f, 0.f, 1.f}));

    vk::RenderingAttachmentInfo depth{};
    depth.imageView = depthAttachment_.view;
    depth.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal;
    depth.loadOp = vk::AttachmentLoadOp::eClear;
    depth.storeOp = vk::AttachmentStoreOp::eDontCare;
    depth.clearValue = vk::ClearValue(vk::ClearDepthStencilValue{1.f, 0});

    vk::RenderingInfo rendering_info{};
    rendering_info.renderArea = vk::Rect2D({0, 0}, extent);
    rendering_info.layerCount = 1;
    rendering_info.colorAttachmentCount = 1;
    rendering_info.pColorAttachments = &color;
    rendering_info.pDepthAttachment = &depth;

    const f32 aspect = static_cast<f32>(extent.width) / static_cast<f32>(extent.height);
    const Mat4 view_proj = camera.projection(aspect) * camera.view();

    {
        ZoneScopedN("Begin Rendering");
        cmdbuf.beginRendering(rendering_info);
    }

    cmdbuf.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline_);
    cmdbuf.setScissor(0, vk::Rect2D({0, 0}, extent));

    cmdbuf.setViewport(0, vk::Viewport{
                              0.0f, 0.0f, static_cast<f32>(extent.width),
                              static_cast<f32>(extent.height), 0.0f, 1.0f});

    {
        ZoneScopedN("Drawing Objects");
        for (const auto& object : objects) {
            const PushConstants push{view_proj * object.transform.matrix()};
            cmdbuf.pushConstants<PushConstants>(*pipelineLayout_, vk::ShaderStageFlagBits::eVertex,
                                                0, push);
            object.model->bind(cmdbuf);
            object.model->draw(cmdbuf);
        }
    }

    cmdbuf.endRendering();

    ::transitionImage(
        cmdbuf, image, vk::ImageLayout::eColorAttachmentOptimal, vk::ImageLayout::ePresentSrcKHR,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::AccessFlagBits2::eColorAttachmentWrite, vk::PipelineStageFlagBits2::eNone, {});

    // Finish recording
    cmdbuf.end();

    return *cmdbuf;
}

auto Renderer::drawFrame(const Vec<ve::Object>& objects, const Camera& camera) -> void {
    ZoneScopedN("Draw Frame");

    auto& sync = semaphoreContext_;
    auto& frame = sync.frames[currentFrame_];

    {
        ZoneScopedN("Waiting for previous frame");
        // Wait until this slot's previous submit has finished.

        // TODO: Fix weird periodic 6x frame slowdown related to this call
        sync.graphics.wait(device_, frame.timelineValue);
    }

    auto acquisition = [&] {
        ZoneScopedN("Acquire Swapchain Image");
        return swapchain_.handle().acquireNextImage(std::numeric_limits<u64>::max(),
                                                    *frame.imageAvailable);
    }();

    auto [result, image_index] = std::move(acquisition);

    if (result == vk::Result::eErrorOutOfDateKHR) {
        recreateSwapchain();
        return;
    }

    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
        throw RuntimeError("Failed to acquire swapchain image");
    }

    const auto cmdbuf = recordCommandBuffer(image_index, objects, camera);

    const u64 signal_value = sync.graphics.next();

    vk::SemaphoreSubmitInfo wait_info{
        *frame.imageAvailable, 0, vk::PipelineStageFlagBits2::eColorAttachmentOutput};

    Arr signal_infos{
        vk::SemaphoreSubmitInfo{
            *sync.presentReady[image_index], 0, vk::PipelineStageFlagBits2::eAllCommands},
        vk::SemaphoreSubmitInfo{
            *sync.graphics.semaphore, signal_value, vk::PipelineStageFlagBits2::eAllCommands}};

    vk::CommandBufferSubmitInfo cmd_info{cmdbuf};
    {
        ZoneScopedN("Queue Submit");
        graphicsQueue_.submit2(vk::SubmitInfo2{{}, wait_info, cmd_info, signal_infos});
    }
    frame.timelineValue = signal_value;

    vk::PresentInfoKHR present_info{
        *sync.presentReady[image_index], *swapchain_.handle(), image_index};

    {
        ZoneScopedN("Present");
        // ...aaannd, present!
        static_cast<void>(graphicsQueue_.presentKHR(present_info));
    }

    currentFrame_ = (currentFrame_ + 1) % framesInFlight;
}
} // namespace qsr::ve
