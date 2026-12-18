#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/GraphicsPipeline.h>

#include "VulkanPipelineApi.h"
#include "VulkanShaderModule.h"

#include <memory>
#include <vector>

namespace sparrow::vulkan {

class VulkanBindingLayoutContext;
struct VulkanBindingLayoutStorage;

class VulkanPipeline : public sparrow::rhi::IGraphicsPipeline {
public:
    VulkanPipeline(const VulkanPipeline&) = delete;
    VulkanPipeline& operator=(const VulkanPipeline&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanPipeline>> Create(
        IVulkanPipelineApi& api,
        VkDevice device,
        const sparrow::rhi::GraphicsPipelineDesc& desc,
        const VulkanBindingLayoutContext* bindingLayouts = nullptr);

    ~VulkanPipeline() override;

    VkPipeline Handle() const { return pipeline_; }
    VkPipelineLayout LayoutHandle() const { return layout_; }
    VkDevice Device() const { return device_; }
    const rhi::AttachmentFormats& Formats() const override { return formats_; }
    const rhi::BindingLayoutDesc* SetLayout(std::size_t set) const override;

private:
    VulkanPipeline(IVulkanPipelineApi& api, VkDevice device, rhi::AttachmentFormats formats,
        std::vector<std::shared_ptr<const VulkanBindingLayoutStorage>> setLayouts);

    IVulkanPipelineApi& api_;
    VkDevice device_;
    VkPipeline pipeline_ = VK_NULL_HANDLE;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    rhi::AttachmentFormats formats_;
    std::vector<std::shared_ptr<const VulkanBindingLayoutStorage>> setLayouts_;
};

}  // namespace sparrow::vulkan
