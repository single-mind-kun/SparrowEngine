#include "VulkanPipeline.h"
#include "VulkanBindingLayout.h"
#include "VulkanTexture.h"

#include <string>
#include <utility>
#include <vector>

namespace sparrow::vulkan {
namespace {

VkFormat ToVkVertexFormat(sparrow::rhi::VertexFormat format) {
    switch (format) {
        case sparrow::rhi::VertexFormat::Float2:
            return VK_FORMAT_R32G32_SFLOAT;
        case sparrow::rhi::VertexFormat::Float3:
            return VK_FORMAT_R32G32B32_SFLOAT;
        default:
            return VK_FORMAT_UNDEFINED;
    }
}

VkCompareOp ToVkCompare(rhi::DepthCompareOp op) {
    switch (op) {
        case rhi::DepthCompareOp::Never: return VK_COMPARE_OP_NEVER;
        case rhi::DepthCompareOp::Less: return VK_COMPARE_OP_LESS;
        case rhi::DepthCompareOp::Equal: return VK_COMPARE_OP_EQUAL;
        case rhi::DepthCompareOp::LessEqual: return VK_COMPARE_OP_LESS_OR_EQUAL;
        case rhi::DepthCompareOp::Greater: return VK_COMPARE_OP_GREATER;
        case rhi::DepthCompareOp::NotEqual: return VK_COMPARE_OP_NOT_EQUAL;
        case rhi::DepthCompareOp::GreaterEqual: return VK_COMPARE_OP_GREATER_OR_EQUAL;
        case rhi::DepthCompareOp::Always: return VK_COMPARE_OP_ALWAYS;
    }
    return VK_COMPARE_OP_NEVER;
}

}  // namespace

sparrow::Result<std::unique_ptr<VulkanPipeline>> VulkanPipeline::Create(
    IVulkanPipelineApi& api,
    VkDevice device,
    const sparrow::rhi::GraphicsPipelineDesc& desc,
    const VulkanBindingLayoutContext* bindingLayouts) {
    auto formats = rhi::PipelineAttachmentFormats(desc);
    std::vector<VkFormat> colorFormats;
    colorFormats.reserve(formats.colors.size());
    for (const auto format : formats.colors) {
        colorFormats.push_back(ToVkTextureFormat(format));
    }
    std::vector<std::shared_ptr<const VulkanBindingLayoutStorage>> retainedLayouts;
    std::vector<VkDescriptorSetLayout> nativeLayouts;
    retainedLayouts.reserve(desc.setLayouts.size());
    nativeLayouts.reserve(desc.setLayouts.size());
    for (const auto* layout : desc.setLayouts) {
        const auto* owned = dynamic_cast<const VulkanBindingLayout*>(layout);
        if (owned == nullptr || !owned->BelongsTo(bindingLayouts)) {
            return Error{ErrorCode::InvalidHandle, "binding layout is from another device"}.WithContext("CreateGraphicsPipeline");
        }
        retainedLayouts.push_back(owned->RetainStorage());
        nativeLayouts.push_back(retainedLayouts.back()->layout);
    }
    std::vector<VkPushConstantRange> pushConstants;
    pushConstants.reserve(desc.pushConstants.size());
    for (const auto& range : desc.pushConstants) {
        pushConstants.push_back({ToVkVisibility(range.visibility), range.offset, range.size});
    }

    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layoutInfo.setLayoutCount = static_cast<std::uint32_t>(nativeLayouts.size());
    layoutInfo.pSetLayouts = nativeLayouts.data();
    layoutInfo.pushConstantRangeCount = static_cast<std::uint32_t>(pushConstants.size());
    layoutInfo.pPushConstantRanges = pushConstants.data();

    const auto* vertexModule = static_cast<const VulkanShaderModule*>(desc.vertex);
    const auto* fragmentModule = static_cast<const VulkanShaderModule*>(desc.fragment);

    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vertexModule->Handle();
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = fragmentModule->Handle();
    stages[1].pName = "main";

    std::vector<VkVertexInputBindingDescription> bindings;
    bindings.reserve(desc.bindings.size());
    for (const auto& binding : desc.bindings) {
        VkVertexInputBindingDescription b{};
        b.binding = binding.binding;
        b.stride = binding.stride;
        b.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        bindings.push_back(b);
    }

    std::vector<VkVertexInputAttributeDescription> attributes;
    attributes.reserve(desc.attributes.size());
    for (const auto& attribute : desc.attributes) {
        VkVertexInputAttributeDescription a{};
        a.location = attribute.location;
        a.binding = attribute.binding;
        a.format = ToVkVertexFormat(attribute.format);
        a.offset = attribute.offset;
        attributes.push_back(a);
    }

    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount = static_cast<std::uint32_t>(bindings.size());
    vertexInput.pVertexBindingDescriptions = bindings.data();
    vertexInput.vertexAttributeDescriptionCount = static_cast<std::uint32_t>(attributes.size());
    vertexInput.pVertexAttributeDescriptions = attributes.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterization{};
    rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterization.polygonMode = VK_POLYGON_MODE_FILL;
    rasterization.cullMode = VK_CULL_MODE_NONE;
    rasterization.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rasterization.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample{};
    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState attachment{};
    attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    const std::vector<VkPipelineColorBlendAttachmentState> blendAttachments(colorFormats.size(), attachment);

    VkPipelineColorBlendStateCreateInfo colorBlend{};
    colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlend.attachmentCount = static_cast<std::uint32_t>(blendAttachments.size());
    colorBlend.pAttachments = blendAttachments.data();

    VkPipelineDepthStencilStateCreateInfo depth{};
    depth.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depth.depthTestEnable = desc.depthTest ? VK_TRUE : VK_FALSE;
    depth.depthWriteEnable = desc.depthWrite ? VK_TRUE : VK_FALSE;
    depth.depthCompareOp = ToVkCompare(desc.depthCompare);

    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkPipelineRenderingCreateInfo rendering{};
    rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    rendering.colorAttachmentCount = static_cast<std::uint32_t>(colorFormats.size());
    rendering.pColorAttachmentFormats = colorFormats.data();
    rendering.depthAttachmentFormat = ToVkTextureFormat(formats.depth);

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.pNext = &rendering;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterization;
    pipelineInfo.pMultisampleState = &multisample;
    pipelineInfo.pColorBlendState = &colorBlend;
    pipelineInfo.pDepthStencilState = &depth;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.renderPass = VK_NULL_HANDLE;

    auto owner = std::unique_ptr<VulkanPipeline>(new VulkanPipeline(api, device, std::move(formats), std::move(retainedLayouts)));
    VkPipelineLayout layout = VK_NULL_HANDLE;
    auto result = api.CreatePipelineLayout(device, &layoutInfo, &layout);
    if (result != VK_SUCCESS) {
        return Error{ErrorCode::BackendFailure, "vkCreatePipelineLayout failed: " + std::to_string(result)}
            .WithContext("vkCreatePipelineLayout");
    }
    owner->layout_ = layout;
    pipelineInfo.layout = layout;

    VkPipeline pipeline = VK_NULL_HANDLE;
    result = api.CreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, &pipeline);
    owner->pipeline_ = pipeline;
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateGraphicsPipelines failed: " + std::to_string(result)}.WithContext("vkCreateGraphicsPipelines");
    }

    return owner;
}

VulkanPipeline::VulkanPipeline(IVulkanPipelineApi& api, VkDevice device, rhi::AttachmentFormats formats,
    std::vector<std::shared_ptr<const VulkanBindingLayoutStorage>> setLayouts)
    : api_(api), device_(device), formats_(std::move(formats)), setLayouts_(std::move(setLayouts)) {}

const rhi::BindingLayoutDesc* VulkanPipeline::SetLayout(std::size_t set) const {
    return set < setLayouts_.size() ? &setLayouts_[set]->desc : nullptr;
}

VulkanPipeline::~VulkanPipeline() {
    if (pipeline_ != VK_NULL_HANDLE) {
        api_.DestroyPipeline(device_, pipeline_);
        pipeline_ = VK_NULL_HANDLE;
    }
    if (layout_ != VK_NULL_HANDLE) {
        api_.DestroyPipelineLayout(device_, layout_);
        layout_ = VK_NULL_HANDLE;
    }
}

}  // namespace sparrow::vulkan
