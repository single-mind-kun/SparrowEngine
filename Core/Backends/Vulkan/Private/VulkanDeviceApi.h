#pragma once

#include "PhysicalDeviceInfo.h"
#include "VulkanAllocator.h"

#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace sparrow::vulkan {

class IVulkanTextureApi;

// 可注入的 Vulkan device 级调用面：把真实 loader 与单元测试 Fake 解耦。
class IVulkanDeviceApi {
public:
    virtual ~IVulkanDeviceApi() = default;

    virtual std::vector<PhysicalDeviceInfo> EnumeratePhysicalDevices(VkInstance instance, VkSurfaceKHR surface) = 0;
    virtual VkResult CreateDevice(std::uint32_t stableId, const VkDeviceCreateInfo* info, VkDevice* out) = 0;
    virtual void DestroyDevice(VkDevice device) = 0;
    virtual VkResult DeviceWaitIdle(VkDevice device) = 0;
    virtual void GetDeviceQueue(VkDevice device, std::uint32_t familyIndex, std::uint32_t queueIndex, VkQueue* out) = 0;
    virtual VkResult QueueWaitIdle(VkQueue queue) = 0;
    virtual VkPhysicalDevice PhysicalDeviceHandle(std::uint32_t stableId) = 0;
    virtual Result<std::unique_ptr<IVulkanAllocator>> CreateAllocator(VkInstance instance, VkPhysicalDevice physicalDevice,
        VkDevice device, IVulkanBufferApi& bufferApi, IVulkanTextureApi& textureApi) = 0;
};

// 真实 Vulkan loader：stableId 即枚举序号，CreateDevice 按序号解析 VkPhysicalDevice。
class RealVulkanDeviceApi : public IVulkanDeviceApi {
public:
    std::vector<PhysicalDeviceInfo> EnumeratePhysicalDevices(VkInstance instance, VkSurfaceKHR surface) override {
        std::uint32_t count = 0;
        vkEnumeratePhysicalDevices(instance, &count, nullptr);
        physicalDevices_.resize(count);
        vkEnumeratePhysicalDevices(instance, &count, physicalDevices_.data());

        std::vector<PhysicalDeviceInfo> infos;
        infos.reserve(count);
        for (std::uint32_t i = 0; i < count; ++i) {
            infos.push_back(BuildInfo(instance, surface, physicalDevices_[i], i));
        }
        return infos;
    }

    VkResult CreateDevice(std::uint32_t stableId, const VkDeviceCreateInfo* info, VkDevice* out) override {
        if (stableId >= physicalDevices_.size()) {
            return VK_ERROR_INITIALIZATION_FAILED;
        }
        return vkCreateDevice(physicalDevices_[stableId], info, nullptr, out);
    }

    void DestroyDevice(VkDevice device) override {
        vkDestroyDevice(device, nullptr);
    }

    VkResult DeviceWaitIdle(VkDevice device) override {
        return vkDeviceWaitIdle(device);
    }

    void GetDeviceQueue(VkDevice device, std::uint32_t familyIndex, std::uint32_t queueIndex, VkQueue* out) override {
        vkGetDeviceQueue(device, familyIndex, queueIndex, out);
    }

    VkResult QueueWaitIdle(VkQueue queue) override {
        return vkQueueWaitIdle(queue);
    }

    VkPhysicalDevice PhysicalDeviceHandle(std::uint32_t stableId) override {
        return stableId < physicalDevices_.size() ? physicalDevices_[stableId] : VK_NULL_HANDLE;
    }

    Result<std::unique_ptr<IVulkanAllocator>> CreateAllocator(VkInstance instance, VkPhysicalDevice physicalDevice,
        VkDevice device, IVulkanBufferApi&, IVulkanTextureApi&) override {
        return CreateVulkanAllocator(instance, physicalDevice, device);
    }

private:
    static PhysicalDeviceInfo BuildInfo(VkInstance instance, VkSurfaceKHR surface, VkPhysicalDevice physicalDevice, std::uint32_t stableId) {
        PhysicalDeviceInfo info;
        info.stableId = stableId;

        VkPhysicalDeviceProperties properties{};
        vkGetPhysicalDeviceProperties(physicalDevice, &properties);
        info.name = properties.deviceName;
        info.apiVersion = properties.apiVersion;
        info.type = MapDeviceType(properties.deviceType);

        std::uint32_t extensionCount = 0;
        vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, nullptr);
        std::vector<VkExtensionProperties> extensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extensionCount, extensions.data());
        for (const auto& extension : extensions) {
            info.extensions.emplace_back(extension.extensionName);
        }

        VkPhysicalDeviceDynamicRenderingFeatures dynamicRendering{};
        dynamicRendering.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
        VkPhysicalDeviceSynchronization2Features synchronization{};
        synchronization.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES;
        dynamicRendering.pNext = &synchronization;
        VkPhysicalDeviceFeatures2 features2{};
        features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features2.pNext = &dynamicRendering;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);
        info.dynamicRendering = dynamicRendering.dynamicRendering == VK_TRUE;
        info.synchronization2 = synchronization.synchronization2 == VK_TRUE;
        info.samplerAnisotropy = features2.features.samplerAnisotropy == VK_TRUE;
        info.maxSamplerAnisotropy = properties.limits.maxSamplerAnisotropy;

        std::uint32_t familyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, nullptr);
        std::vector<VkQueueFamilyProperties> families(familyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &familyCount, families.data());
        for (std::uint32_t i = 0; i < familyCount; ++i) {
            QueueFamilyInfo family;
            family.index = i;
            family.graphics = (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
            if (surface != VK_NULL_HANDLE) {
                VkBool32 presentSupport = VK_FALSE;
                vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &presentSupport);
                family.present = presentSupport == VK_TRUE;
            }
            info.queueFamilies.push_back(family);
        }
        info.surfaceSupport = surface != VK_NULL_HANDLE && HasPresent(info);

        VkPhysicalDeviceMemoryProperties memoryProperties{};
        vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
        std::uint64_t localMemory = 0;
        for (std::uint32_t i = 0; i < memoryProperties.memoryHeapCount; ++i) {
            if (memoryProperties.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
                localMemory += memoryProperties.memoryHeaps[i].size;
            }
        }
        info.localMemoryBytes = localMemory;

        return info;
    }

    static sparrow::rhi::DeviceType MapDeviceType(VkPhysicalDeviceType type) {
        switch (type) {
            case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
                return sparrow::rhi::DeviceType::DiscreteGpu;
            case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
                return sparrow::rhi::DeviceType::IntegratedGpu;
            case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
                return sparrow::rhi::DeviceType::VirtualGpu;
            case VK_PHYSICAL_DEVICE_TYPE_CPU:
                return sparrow::rhi::DeviceType::Cpu;
            default:
                return sparrow::rhi::DeviceType::Other;
        }
    }

    static bool HasPresent(const PhysicalDeviceInfo& info) {
        for (const auto& family : info.queueFamilies) {
            if (family.present) {
                return true;
            }
        }
        return false;
    }

    std::vector<VkPhysicalDevice> physicalDevices_;
};

}  // namespace sparrow::vulkan
