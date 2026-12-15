#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/ShaderModule.h>

#include "VulkanPipelineApi.h"

#include <memory>

namespace sparrow::vulkan {

class VulkanShaderModule : public sparrow::rhi::IShaderModule {
public:
    VulkanShaderModule(const VulkanShaderModule&) = delete;
    VulkanShaderModule& operator=(const VulkanShaderModule&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanShaderModule>> Create(IVulkanPipelineApi& api, VkDevice device, const sparrow::rhi::ShaderModuleDesc& desc);

    ~VulkanShaderModule() override;

    bool IsValid() const override { return module_ != VK_NULL_HANDLE; }
    VkShaderModule Handle() const { return module_; }

private:
    VulkanShaderModule(IVulkanPipelineApi& api, VkDevice device, VkShaderModule module);

    IVulkanPipelineApi& api_;
    VkDevice device_;
    VkShaderModule module_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
