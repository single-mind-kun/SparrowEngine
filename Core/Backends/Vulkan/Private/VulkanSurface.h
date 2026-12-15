#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/Platform/NativeWindowHandle.h>

#include "VulkanInstanceApi.h"

#include <memory>

namespace sparrow::vulkan {

// RAII 拥有 VkSurfaceKHR，从 NativeWindowHandle 创建（Phase 1 仅 Win32）。
class VulkanSurface {
public:
    VulkanSurface(const VulkanSurface&) = delete;
    VulkanSurface& operator=(const VulkanSurface&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanSurface>> Create(
        IVulkanInstanceApi& api,
        VkInstance instance,
        const sparrow::platform::NativeWindowHandle& handle);

    ~VulkanSurface();

    VkSurfaceKHR Handle() const { return surface_; }

private:
    VulkanSurface(IVulkanInstanceApi& api, VkInstance instance, VkSurfaceKHR surface);

    IVulkanInstanceApi& api_;
    VkInstance instance_;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
