#pragma once

#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <string>
#include <vector>

namespace sparrow::vulkan {

// 可注入的 Vulkan instance 级调用面：把真实 loader 与单元测试 Fake 解耦。
class IVulkanInstanceApi {
public:
    virtual ~IVulkanInstanceApi() = default;

    virtual std::vector<std::string> EnumerateExtensions() = 0;
    virtual std::vector<std::string> EnumerateLayers() = 0;
    virtual VkResult CreateInstance(const VkInstanceCreateInfo* info, VkInstance* out) = 0;
    virtual void DestroyInstance(VkInstance instance) = 0;
    virtual VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* info, VkDebugUtilsMessengerEXT* out) = 0;
    virtual void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT messenger) = 0;
    virtual VkResult CreateWin32SurfaceKHR(VkInstance instance, const VkWin32SurfaceCreateInfoKHR* info, VkSurfaceKHR* out) = 0;
    virtual void DestroySurfaceKHR(VkInstance instance, VkSurfaceKHR surface) = 0;
};

// 真实 Vulkan loader：核心入口直接调用，扩展入口经 vkGetInstanceProcAddr 加载。
class RealVulkanInstanceApi : public IVulkanInstanceApi {
public:
    std::vector<std::string> EnumerateExtensions() override {
        std::uint32_t count = 0;
        vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr);
        std::vector<VkExtensionProperties> properties(count);
        vkEnumerateInstanceExtensionProperties(nullptr, &count, properties.data());
        std::vector<std::string> names;
        names.reserve(count);
        for (const auto& property : properties) {
            names.emplace_back(property.extensionName);
        }
        return names;
    }

    std::vector<std::string> EnumerateLayers() override {
        std::uint32_t count = 0;
        vkEnumerateInstanceLayerProperties(&count, nullptr);
        std::vector<VkLayerProperties> properties(count);
        vkEnumerateInstanceLayerProperties(&count, properties.data());
        std::vector<std::string> names;
        names.reserve(count);
        for (const auto& property : properties) {
            names.emplace_back(property.layerName);
        }
        return names;
    }

    VkResult CreateInstance(const VkInstanceCreateInfo* info, VkInstance* out) override {
        return vkCreateInstance(info, nullptr, out);
    }

    void DestroyInstance(VkInstance instance) override {
        vkDestroyInstance(instance, nullptr);
    }

    VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* info, VkDebugUtilsMessengerEXT* out) override {
        const auto fn = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        if (fn == nullptr) {
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
        return fn(instance, info, nullptr, out);
    }

    void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT messenger) override {
        const auto fn = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (fn != nullptr) {
            fn(instance, messenger, nullptr);
        }
    }

    VkResult CreateWin32SurfaceKHR(VkInstance instance, const VkWin32SurfaceCreateInfoKHR* info, VkSurfaceKHR* out) override {
        const auto fn = reinterpret_cast<PFN_vkCreateWin32SurfaceKHR>(vkGetInstanceProcAddr(instance, "vkCreateWin32SurfaceKHR"));
        if (fn == nullptr) {
            return VK_ERROR_EXTENSION_NOT_PRESENT;
        }
        return fn(instance, info, nullptr, out);
    }

    void DestroySurfaceKHR(VkInstance instance, VkSurfaceKHR surface) override {
        const auto fn = reinterpret_cast<PFN_vkDestroySurfaceKHR>(vkGetInstanceProcAddr(instance, "vkDestroySurfaceKHR"));
        if (fn != nullptr) {
            fn(instance, surface, nullptr);
        }
    }
};

}  // namespace sparrow::vulkan
