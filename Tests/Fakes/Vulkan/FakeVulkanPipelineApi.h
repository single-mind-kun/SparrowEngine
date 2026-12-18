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
    bool SupportsDescriptorSetLayout(VkDevice, const VkDescriptorSetLayoutCreateInfo*) override { return true; }
    VkResult CreateDescriptorSetLayout(VkDevice, const VkDescriptorSetLayoutCreateInfo* info,
        VkDescriptorSetLayout* out) override {
        descriptorBindings.clear();
        if (info->bindingCount != 0) {
            descriptorBindings.assign(info->pBindings, info->pBindings + info->bindingCount);
        }
        ++descriptorLayoutCreates;
        lastDescriptorLayout = reinterpret_cast<VkDescriptorSetLayout>(static_cast<std::uintptr_t>(descriptorLayoutCreates));
        *out = lastDescriptorLayout;
        return VK_SUCCESS;
    }
    void DestroyDescriptorSetLayout(VkDevice, VkDescriptorSetLayout) override { ++descriptorLayoutDestroys; }
    VkResult CreatePipelineLayout(VkDevice, const VkPipelineLayoutCreateInfo* info, VkPipelineLayout* out) override {
        ++pipelineLayoutCreates;
        setLayouts.clear();
        pushConstants.clear();
        if (info->setLayoutCount != 0) {
            setLayouts.assign(info->pSetLayouts, info->pSetLayouts + info->setLayoutCount);
        }
        if (info->pushConstantRangeCount != 0) {
            pushConstants.assign(info->pPushConstantRanges, info->pPushConstantRanges + info->pushConstantRangeCount);
        }
        *out = reinterpret_cast<VkPipelineLayout>(0x2);
        return VK_SUCCESS;
    }
    void DestroyPipelineLayout(VkDevice, VkPipelineLayout) override { ++pipelineLayoutDestroys; }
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
        if (pipelineResult == VK_SUCCESS) {
            *out = reinterpret_cast<VkPipeline>(0x3);
        }
        return pipelineResult;
    }
    void DestroyPipeline(VkDevice, VkPipeline) override {}

    VkFormat colorAttachmentFormat = VK_FORMAT_UNDEFINED;
    VkFormat depthAttachmentFormat = VK_FORMAT_UNDEFINED;
    bool depthTest = false;
    bool depthWrite = false;
    VkCompareOp depthCompare = VK_COMPARE_OP_NEVER;
    int destroyCalls = 0;
    int descriptorLayoutCreates = 0;
    int descriptorLayoutDestroys = 0;
    int pipelineLayoutCreates = 0;
    int pipelineLayoutDestroys = 0;
    VkResult pipelineResult = VK_SUCCESS;
    VkDescriptorSetLayout lastDescriptorLayout = VK_NULL_HANDLE;
    std::vector<VkDescriptorSetLayoutBinding> descriptorBindings;
    std::vector<VkDescriptorSetLayout> setLayouts;
    std::vector<VkPushConstantRange> pushConstants;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
