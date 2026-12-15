#define VK_USE_PLATFORM_WIN32_KHR

#include "VulkanSurface.h"

#include <windows.h>

#include <string>

namespace sparrow::vulkan {

sparrow::Result<std::unique_ptr<VulkanSurface>> VulkanSurface::Create(
    IVulkanInstanceApi& api,
    VkInstance instance,
    const sparrow::platform::NativeWindowHandle& handle) {
    auto windows = handle.AsWindows();
    if (!windows) {
        return sparrow::Error{sparrow::ErrorCode::InvalidNativeHandle, "native handle is not a valid Windows handle"}
            .WithContext("VulkanSurface::Create");
    }

    VkWin32SurfaceCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    info.hinstance = static_cast<HINSTANCE>(windows.Value().instance);
    info.hwnd = static_cast<HWND>(windows.Value().window);

    VkSurfaceKHR surface = VK_NULL_HANDLE;
    const VkResult result = api.CreateWin32SurfaceKHR(instance, &info, &surface);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateWin32SurfaceKHR failed: " + std::to_string(result)}
            .WithContext("vkCreateWin32SurfaceKHR");
    }

    return std::unique_ptr<VulkanSurface>(new VulkanSurface(api, instance, surface));
}

VulkanSurface::VulkanSurface(IVulkanInstanceApi& api, VkInstance instance, VkSurfaceKHR surface)
    : api_(api), instance_(instance), surface_(surface) {}

VulkanSurface::~VulkanSurface() {
    if (surface_ != VK_NULL_HANDLE) {
        api_.DestroySurfaceKHR(instance_, surface_);
        surface_ = VK_NULL_HANDLE;
    }
}

}  // namespace sparrow::vulkan
