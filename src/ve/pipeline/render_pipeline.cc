#include "ve/model.hh"
#include "ve/push_constants.hh"
#include "ve/renderer.hh"
#include "vulkan/vulkan.hpp"

#include <filesystem>
#include <fstream>
#include <syntax/syntax.hh>
#include <vulkan/vulkan_raii.hpp>

namespace {

must_use auto readSpirv(const std::filesystem::path& path) -> qsr::Vec<qsr::u32> {
    using namespace qsr;

    std::ifstream file(path, std::ios::binary | std::ios::ate);

    if (!file)
        throw RuntimeError("Failed to open shader ({})", path.string());

    const auto byte_count = static_cast<usize>(file.tellg());

    if (byte_count == 0 || byte_count % sizeof(u32) != 0)
        throw RuntimeError("({}) is not valid SPIR-V", path.string());

    Vec<u32> words(byte_count / sizeof(u32));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(words.data()), static_cast<std::streamsize>(byte_count));

    return words;
}

must_use auto createShaderModule(const vk::raii::Device& device, const std::filesystem::path& path)
    -> vk::raii::ShaderModule {
    const auto code = ::readSpirv(path);

    vk::ShaderModuleCreateInfo shader_module_ci{};
    shader_module_ci.codeSize = code.size() * sizeof(qsr::u32);
    shader_module_ci.pCode = code.data();

    return vk::raii::ShaderModule(device, shader_module_ci);
}

} // namespace

namespace qsr::ve {

// TODO: Pipeline builder class

must_use auto createPipelineLayout(const vk::raii::Device& device) -> vk::raii::PipelineLayout {
    vk::PushConstantRange range{};
    range.stageFlags = vk::ShaderStageFlagBits::eVertex;
    range.offset = 0;
    range.size = sizeof(qsr::ve::PushConstants);

    vk::PipelineLayoutCreateInfo layout_ci{};
    layout_ci.pushConstantRangeCount = 1;
    layout_ci.pPushConstantRanges = &range;
    return vk::raii::PipelineLayout(device, layout_ci);
}

auto Renderer::createGraphicsPipeline() -> void {
    pipelineLayout_ = createPipelineLayout(device_);

    // Shader module containing what's necessary to draw a triangle
    const vk::raii::ShaderModule triangle_shader =
        ::createShaderModule(device_, "shader/spirv/model.spv");

    Arr<vk::PipelineShaderStageCreateInfo, 2> shader_stages;

    shader_stages[0].stage = vk::ShaderStageFlagBits::eVertex;
    shader_stages[0].module = *triangle_shader;
    shader_stages[0].pName = "vertexMain";

    shader_stages[1].stage = vk::ShaderStageFlagBits::eFragment;
    shader_stages[1].module = *triangle_shader;
    shader_stages[1].pName = "fragmentMain";

    const auto bindings = Model::Vertex::getBindingDesc();
    const auto attribs = Model::Vertex::getAttribDesc();
    const auto vertex_input = vk::PipelineVertexInputStateCreateInfo{}
                                  .setVertexBindingDescriptions(bindings)
                                  .setVertexAttributeDescriptions(attribs);

    vk::PipelineInputAssemblyStateCreateInfo input_assembly{};
    input_assembly.topology = vk::PrimitiveTopology::eTriangleList;

    vk::PipelineViewportStateCreateInfo viewport_state{};
    viewport_state.viewportCount = 1;
    viewport_state.scissorCount = 1;

    vk::PipelineRasterizationStateCreateInfo rasterization{};
    rasterization.polygonMode = vk::PolygonMode::eFill;
    rasterization.cullMode = vk::CullModeFlagBits::eBack;
    rasterization.frontFace = vk::FrontFace::eCounterClockwise;
    rasterization.lineWidth = 1.f;

    vk::PipelineMultisampleStateCreateInfo multisample{};
    multisample.rasterizationSamples = vk::SampleCountFlagBits::e1;

    vk::PipelineDepthStencilStateCreateInfo depth_stencil{};
    depth_stencil.depthTestEnable = vk::True;
    depth_stencil.depthWriteEnable = vk::True;
    depth_stencil.depthCompareOp = vk::CompareOp::eLess;

    vk::PipelineColorBlendAttachmentState blend_attachment{};
    blend_attachment.blendEnable = vk::False;
    blend_attachment.colorWriteMask =
        vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
        vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;

    vk::PipelineColorBlendStateCreateInfo color_blend{};
    color_blend.attachmentCount = 1;
    color_blend.pAttachments = &blend_attachment;

    const Arr dynamic_states{vk::DynamicState::eViewport, vk::DynamicState::eScissor};

    vk::PipelineDynamicStateCreateInfo dynamic_state{};
    dynamic_state.dynamicStateCount = static_cast<u32>(dynamic_states.size());
    dynamic_state.pDynamicStates = dynamic_states.data();

    // Dynamic rendering config
    const vk::Format color_format = swapchain_.format();

    vk::PipelineRenderingCreateInfo rendering_ci{};
    rendering_ci.colorAttachmentCount = 1;
    rendering_ci.pColorAttachmentFormats = &color_format;
    rendering_ci.depthAttachmentFormat = depthAttachment_.format;

    // Graphics pipeline creation.
    vk::GraphicsPipelineCreateInfo pipeline_ci{};
    pipeline_ci.pNext = &rendering_ci;
    pipeline_ci.stageCount = static_cast<u32>(shader_stages.size());
    pipeline_ci.pStages = shader_stages.data();
    pipeline_ci.pVertexInputState = &vertex_input;
    pipeline_ci.pInputAssemblyState = &input_assembly;
    pipeline_ci.pViewportState = &viewport_state;
    pipeline_ci.pRasterizationState = &rasterization;
    pipeline_ci.pMultisampleState = &multisample;
    pipeline_ci.pDepthStencilState = &depth_stencil;
    pipeline_ci.pColorBlendState = &color_blend;
    pipeline_ci.pDynamicState = &dynamic_state;
    pipeline_ci.layout = *pipelineLayout_;
    pipeline_ci.renderPass = nullptr;

    pipeline_ = vk::raii::Pipeline(device_, nullptr, pipeline_ci);

    ::qlog("Created graphics pipeline", ::LogLevel::Info);
}
} // namespace qsr::ve
