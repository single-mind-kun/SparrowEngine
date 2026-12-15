#pragma once

#include <Sparrow/Foundation/Result.h>

#include "VulkanInstanceApi.h"

#include <memory>
#include <vector>

namespace sparrow::vulkan {

// RAII 拥有 VkInstance，创建前校验必需扩展与可选层。
class VulkanInstance {
public:
    VulkanInstance(const VulkanInstance&) = delete;
    VulkanInstance& operator=(const VulkanInstance&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanInstance>> Create(
        IVulkanInstanceApi& api,
        const std::vector<const char*>& requiredExtensions,
        bool enableValidation);

    ~VulkanInstance();

    VkInstance Handle() const { return instance_; }

private:
    VulkanInstance(IVulkanInstanceApi& api, VkInstance instance);

    IVulkanInstanceApi& api_;
    VkInstance instance_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
