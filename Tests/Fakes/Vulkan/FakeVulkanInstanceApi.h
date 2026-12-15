#pragma once

#include "VulkanInstanceApi.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::test {

// CPU-only Vulkan instance 替身：记录销毁顺序并可注入调用结果。
class FakeVulkanInstanceApi : public sparrow::vulkan::IVulkanInstanceApi {
public:
    std::vector<std::string> EnumerateExtensions() override { return extensions; }
    std::vector<std::string> EnumerateLayers() override { return layers; }

    VkResult CreateInstance(const VkInstanceCreateInfo* info, VkInstance* out) override {
        ++createInstanceCalls;
        if (info != nullptr && info->pApplicationInfo != nullptr) {
            requestedApiVersion = info->pApplicationInfo->apiVersion;
        }
        if (createInstanceResult == VK_SUCCESS) {
            *out = reinterpret_cast<VkInstance>(0x1);
        }
        return createInstanceResult;
    }

    void DestroyInstance(VkInstance) override { events_.push_back("DestroyInstance"); }

    VkResult CreateDebugUtilsMessengerEXT(VkInstance, const VkDebugUtilsMessengerCreateInfoEXT*, VkDebugUtilsMessengerEXT* out) override {
        ++createMessengerCalls;
        if (createMessengerResult == VK_SUCCESS) {
            *out = reinterpret_cast<VkDebugUtilsMessengerEXT>(0x2);
        }
        return createMessengerResult;
    }

    void DestroyDebugUtilsMessengerEXT(VkInstance, VkDebugUtilsMessengerEXT) override { events_.push_back("DestroyMessenger"); }

    VkResult CreateWin32SurfaceKHR(VkInstance, const VkWin32SurfaceCreateInfoKHR*, VkSurfaceKHR* out) override {
        ++createSurfaceCalls;
        if (createSurfaceResult == VK_SUCCESS) {
            *out = reinterpret_cast<VkSurfaceKHR>(0x3);
        }
        return createSurfaceResult;
    }

    void DestroySurfaceKHR(VkInstance, VkSurfaceKHR) override { events_.push_back("DestroySurface"); }

    std::vector<std::string> extensions;
    std::vector<std::string> layers;
    VkResult createInstanceResult = VK_SUCCESS;
    VkResult createMessengerResult = VK_SUCCESS;
    VkResult createSurfaceResult = VK_SUCCESS;
    std::uint32_t requestedApiVersion = 0;
    int createInstanceCalls = 0;
    int createMessengerCalls = 0;
    int createSurfaceCalls = 0;
    std::vector<std::string> events_;
};

// 全部扩展与层可用。
inline FakeVulkanInstanceApi FullyCapableApi() {
    FakeVulkanInstanceApi api;
    api.extensions = {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
    api.layers = {"VK_LAYER_KHRONOS_validation"};
    return api;
}

inline std::vector<const char*> RequiredExtensions() {
    return {VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_WIN32_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME};
}

}  // namespace sparrow::test
