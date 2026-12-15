#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/GraphicsPipeline.h>

#include "VulkanPipelineApi.h"
#include "VulkanShaderModule.h"

#include <memory>

namespace sparrow::vulkan {

class VulkanPipeline : public sparrow::rhi::IGraphicsPipeline {
public:
    VulkanPipeline(const VulkanPipeline&) = delete;
    VulkanPipeline& operator=(const VulkanPipeline&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanPipeline>> Create(
        IVulkanPipelineApi& api,
        VkDevice device,
        const sparrow::rhi::GraphicsPipelineDesc& desc,
        VkFormat colorFormat);

    ~VulkanPipeline() override;

    VkPipeline Handle() const { return pipeline_; }

private:
    VulkanPipeline(IVulkanPipelineApi& api, VkDevice device, VkPipeline pipeline, VkPipelineLayout layout);

    IVulkanPipelineApi& api_;
    VkDevice device_;
    VkPipeline pipeline_ = VK_NULL_HANDLE;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
