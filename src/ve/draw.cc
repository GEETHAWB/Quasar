#include "glm/ext/matrix_clip_space.hpp"
#include "ve/object.hh"
#include "ve/push_constants.hh"
#include "ve/renderer.hh"
#include "vulkan/vulkan.hpp"

#include <cassert>
#include <limits>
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

auto Renderer::recordCommandBuffer(u32 image_index, Vec<ve::Object> objects) -> vk::CommandBuffer {
    auto& cmdbuf = commandContext_.frames[currentFrame_].begin();

    const vk::Image image = swapchain_.image(image_index);
    const vk::ImageView view = swapchain_.view(image_index);
    const vk::Extent2D extent = swapchain_.extent();

    ::transitionImage(cmdbuf, image, vk::ImageLayout::eUndefined,
                      vk::ImageLayout::eColorAttachmentOptimal, vk::PipelineStageFlagBits2::eNone,
                      {}, vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                      vk::AccessFlagBits2::eColorAttachmentWrite);

    // Color Attachment
    vk::RenderingAttachmentInfo color{};
    color.imageView = view;
    color.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
    color.loadOp = vk::AttachmentLoadOp::eClear;
    color.storeOp = vk::AttachmentStoreOp::eStore;
    color.clearValue = vk::ClearValue(vk::ClearColorValue(Arr{0.f, 0.f, 0.f, 1.f}));

    vk::RenderingInfo rendering_info{};
    rendering_info.renderArea = vk::Rect2D({0, 0}, extent);
    rendering_info.layerCount = 1;
    rendering_info.colorAttachmentCount = 1;
    rendering_info.pColorAttachments = &color;

    const Mat4 pview = glm::translate(Mat4{1.f}, Vec3{0.f, 0.f, -3.f});

    Mat4 proj = glm::perspective(glm::radians(60.f),
                                 static_cast<f32>(extent.width) / static_cast<f32>(extent.height),
                                 .1f, 100.f);
    proj[1][1] *= -1.f;

    cmdbuf.beginRendering(rendering_info);

    cmdbuf.bindPipeline(vk::PipelineBindPoint::eGraphics, *pipeline_);
    cmdbuf.setScissor(0, vk::Rect2D({0, 0}, extent));

    cmdbuf.setViewport(0, vk::Viewport{
                              0.0f, 0.0f, static_cast<f32>(extent.width),
                              static_cast<f32>(extent.height), 0.0f, 1.0f});

    for (const auto& object : objects) {
        const PushConstants push{proj * pview * object.transform.matrix()};
        cmdbuf.pushConstants<PushConstants>(*pipelineLayout_, vk::ShaderStageFlagBits::eVertex, 0,
                                            push);
        object.model->bind(cmdbuf);
        object.model->draw(cmdbuf);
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

auto Renderer::drawFrame(Vec<ve::Object> objects) -> void {
    auto& sync = semaphoreContext_;
    auto& frame = sync.frames[currentFrame_];

    // Wait until this slot's previous submit has finished.
    sync.graphics.wait(device_, frame.timelineValue);

    auto [result, image_index] = swapchain_.handle().acquireNextImage(
        std::numeric_limits<u64>::max(), *frame.imageAvailable);

    if (result == vk::Result::eErrorOutOfDateKHR) {
        recreateSwapchain();
        return;
    }

    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
        throw RuntimeError("Failed to acquire swapchain image");
    }

    const auto cmdbuf = recordCommandBuffer(image_index, objects);

    const u64 signal_value = sync.graphics.next();

    vk::SemaphoreSubmitInfo wait_info{
        *frame.imageAvailable, 0, vk::PipelineStageFlagBits2::eColorAttachmentOutput};

    Arr signal_infos{
        vk::SemaphoreSubmitInfo{
            *sync.presentReady[image_index], 0, vk::PipelineStageFlagBits2::eAllCommands},
        vk::SemaphoreSubmitInfo{
            *sync.graphics.semaphore, signal_value, vk::PipelineStageFlagBits2::eAllCommands}};

    vk::CommandBufferSubmitInfo cmd_info{cmdbuf};

    graphicsQueue_.submit2(vk::SubmitInfo2{{}, wait_info, cmd_info, signal_infos});

    frame.timelineValue = signal_value;

    vk::PresentInfoKHR present_info{
        *sync.presentReady[image_index], *swapchain_.handle(), image_index};

    // ...aaannd, present!
    static_cast<void>(graphicsQueue_.presentKHR(present_info));

    currentFrame_ = (currentFrame_ + 1) % framesInFlight;
}
} // namespace qsr::ve
