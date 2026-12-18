#pragma once

#include "VulkanPipelineApi.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::test {

// CPU-only Vulkan shader/pipeline 替身。
class FakeVulkanPipelineApi : public sparrow::vulkan::IVulkanPipelineApi {
public:
    VkResult CreateShaderModule(VkDevice, const VkShaderModuleCreateInfo*, VkShaderModule* out) override {
        events_.push_back("CreateShaderModule");
        *out = reinterpret_cast<VkShaderModule>(0x1);
        return VK_SUCCESS;
    }
    void DestroyShaderModule(VkDevice, VkShaderModule) override { ++destroyCalls; }
    VkResult CreatePipelineLayout(VkDevice, const VkPipelineLayoutCreateInfo*, VkPipelineLayout* out) override {
        *out = reinterpret_cast<VkPipelineLayout>(0x2);
        return VK_SUCCESS;
    }
    void DestroyPipelineLayout(VkDevice, VkPipelineLayout) override {}
    VkResult CreateGraphicsPipelines(VkDevice, VkPipelineCache, std::uint32_t, const VkGraphicsPipelineCreateInfo* infos, VkPipeline* out) override {
        if (infos != nullptr && infos[0].pNext != nullptr) {
            const auto* rendering = static_cast<const VkPipelineRenderingCreateInfo*>(infos[0].pNext);
            colorAttachmentFormat = rendering->pColorAttachmentFormats[0];
            depthAttachmentFormat = rendering->depthAttachmentFormat;
            if (const auto* depth = infos[0].pDepthStencilState) {
                depthTest = depth->depthTestEnable == VK_TRUE;
                depthWrite = depth->depthWriteEnable == VK_TRUE;
                depthCompare = depth->depthCompareOp;
            }
        }
        *out = reinterpret_cast<VkPipeline>(0x3);
        return VK_SUCCESS;
    }
    void DestroyPipeline(VkDevice, VkPipeline) override {}

    VkFormat colorAttachmentFormat = VK_FORMAT_UNDEFINED;
    VkFormat depthAttachmentFormat = VK_FORMAT_UNDEFINED;
    bool depthTest = false;
    bool depthWrite = false;
    VkCompareOp depthCompare = VK_COMPARE_OP_NEVER;
    int destroyCalls = 0;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
