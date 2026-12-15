#include "VulkanShaderModule.h"

#include <cstring>
#include <string>
#include <vector>

namespace sparrow::vulkan {

sparrow::Result<std::unique_ptr<VulkanShaderModule>> VulkanShaderModule::Create(
    IVulkanPipelineApi& api,
    VkDevice device,
    const sparrow::rhi::ShaderModuleDesc& desc) {
    std::vector<std::uint32_t> words(desc.codeSize / 4);
    std::memcpy(words.data(), desc.code, desc.codeSize);

    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = words.size() * sizeof(std::uint32_t);
    info.pCode = words.data();

    VkShaderModule module = VK_NULL_HANDLE;
    const VkResult result = api.CreateShaderModule(device, &info, &module);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateShaderModule failed: " + std::to_string(result)}.WithContext("vkCreateShaderModule");
    }
    return std::unique_ptr<VulkanShaderModule>(new VulkanShaderModule(api, device, module));
}

VulkanShaderModule::VulkanShaderModule(IVulkanPipelineApi& api, VkDevice device, VkShaderModule module)
    : api_(api), device_(device), module_(module) {}

VulkanShaderModule::~VulkanShaderModule() {
    if (module_ != VK_NULL_HANDLE) {
        api_.DestroyShaderModule(device_, module_);
        module_ = VK_NULL_HANDLE;
    }
}

}  // namespace sparrow::vulkan
