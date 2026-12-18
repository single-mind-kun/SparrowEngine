#pragma once

#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>

namespace sparrow::vulkan {

// 可注入的 Vulkan shader/pipeline 调用面。
class IVulkanPipelineApi {
public:
    virtual ~IVulkanPipelineApi() = default;

    virtual VkResult CreateShaderModule(VkDevice device, const VkShaderModuleCreateInfo* info, VkShaderModule* out) = 0;
    virtual void DestroyShaderModule(VkDevice device, VkShaderModule module) = 0;
    virtual bool SupportsDescriptorSetLayout(VkDevice device, const VkDescriptorSetLayoutCreateInfo* info) = 0;
    virtual VkResult CreateDescriptorSetLayout(VkDevice device, const VkDescriptorSetLayoutCreateInfo* info,
        VkDescriptorSetLayout* out) = 0;
    virtual void DestroyDescriptorSetLayout(VkDevice device, VkDescriptorSetLayout layout) = 0;
    virtual VkResult CreatePipelineLayout(VkDevice device, const VkPipelineLayoutCreateInfo* info, VkPipelineLayout* out) = 0;
    virtual void DestroyPipelineLayout(VkDevice device, VkPipelineLayout layout) = 0;
    virtual VkResult CreateGraphicsPipelines(VkDevice device, VkPipelineCache cache, std::uint32_t count, const VkGraphicsPipelineCreateInfo* infos, VkPipeline* out) = 0;
    virtual void DestroyPipeline(VkDevice device, VkPipeline pipeline) = 0;
};

// 真实 Vulkan loader。
class RealVulkanPipelineApi : public IVulkanPipelineApi {
public:
    VkResult CreateShaderModule(VkDevice device, const VkShaderModuleCreateInfo* info, VkShaderModule* out) override { return vkCreateShaderModule(device, info, nullptr, out); }
    void DestroyShaderModule(VkDevice device, VkShaderModule module) override { vkDestroyShaderModule(device, module, nullptr); }
    bool SupportsDescriptorSetLayout(VkDevice device, const VkDescriptorSetLayoutCreateInfo* info) override {
        VkDescriptorSetLayoutSupport support{};
        support.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_SUPPORT;
        vkGetDescriptorSetLayoutSupport(device, info, &support);
        return support.supported == VK_TRUE;
    }
    VkResult CreateDescriptorSetLayout(VkDevice device, const VkDescriptorSetLayoutCreateInfo* info,
        VkDescriptorSetLayout* out) override {
        return vkCreateDescriptorSetLayout(device, info, nullptr, out);
    }
    void DestroyDescriptorSetLayout(VkDevice device, VkDescriptorSetLayout layout) override {
        vkDestroyDescriptorSetLayout(device, layout, nullptr);
    }
    VkResult CreatePipelineLayout(VkDevice device, const VkPipelineLayoutCreateInfo* info, VkPipelineLayout* out) override { return vkCreatePipelineLayout(device, info, nullptr, out); }
    void DestroyPipelineLayout(VkDevice device, VkPipelineLayout layout) override { vkDestroyPipelineLayout(device, layout, nullptr); }
    VkResult CreateGraphicsPipelines(VkDevice device, VkPipelineCache cache, std::uint32_t count, const VkGraphicsPipelineCreateInfo* infos, VkPipeline* out) override { return vkCreateGraphicsPipelines(device, cache, count, infos, nullptr, out); }
    void DestroyPipeline(VkDevice device, VkPipeline pipeline) override { vkDestroyPipeline(device, pipeline, nullptr); }
};

}  // namespace sparrow::vulkan
