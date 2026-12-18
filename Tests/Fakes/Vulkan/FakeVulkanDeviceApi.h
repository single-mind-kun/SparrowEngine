#pragma once

#include "VulkanDeviceApi.h"
#include "FakeVulkanAllocator.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::test {

// CPU-only Vulkan device 替身：记录创建参数、销毁顺序并注入结果。
class FakeVulkanDeviceApi : public sparrow::vulkan::IVulkanDeviceApi {
public:
    std::vector<sparrow::vulkan::PhysicalDeviceInfo> EnumeratePhysicalDevices(VkInstance, VkSurfaceKHR) override {
        return devices;
    }

    VkResult CreateDevice(std::uint32_t, const VkDeviceCreateInfo* info, VkDevice* out) override {
        ++createDeviceCalls;
        if (info != nullptr) {
            samplerAnisotropyEnabled = info->pEnabledFeatures != nullptr &&
                info->pEnabledFeatures->samplerAnisotropy == VK_TRUE;
            for (std::uint32_t i = 0; i < info->enabledExtensionCount; ++i) {
                enabledExtensions.emplace_back(info->ppEnabledExtensionNames[i]);
            }
            if (info->pNext != nullptr) {
                const auto* dynamicRendering = static_cast<const VkPhysicalDeviceDynamicRenderingFeatures*>(info->pNext);
                dynamicRenderingEnabled = dynamicRendering->dynamicRendering == VK_TRUE;
                const auto* synchronization = static_cast<const VkPhysicalDeviceSynchronization2Features*>(dynamicRendering->pNext);
                synchronization2Enabled = synchronization != nullptr && synchronization->synchronization2 == VK_TRUE;
            }
        }
        if (createResult == VK_SUCCESS) {
            *out = reinterpret_cast<VkDevice>(0x1);
        }
        return createResult;
    }

    void DestroyDevice(VkDevice) override {
        events_.push_back("DestroyDevice");
        if (allocationLifecycle != nullptr) {
            allocationLifecycle->emplace_back("DestroyDevice");
        }
    }

    VkResult DeviceWaitIdle(VkDevice) override {
        events_.push_back("WaitIdle");
        return VK_SUCCESS;
    }

    void GetDeviceQueue(VkDevice, std::uint32_t familyIndex, std::uint32_t, VkQueue* out) override {
        *out = reinterpret_cast<VkQueue>(0x100 + familyIndex);
    }

    VkResult QueueWaitIdle(VkQueue) override { return VK_SUCCESS; }

    VkPhysicalDevice PhysicalDeviceHandle(std::uint32_t) override {
        return physicalDevice;
    }

    sparrow::Result<std::unique_ptr<vulkan::IVulkanAllocator>> CreateAllocator(VkInstance, VkPhysicalDevice adapter,
        VkDevice device, vulkan::IVulkanBufferApi& bufferApi, vulkan::IVulkanTextureApi& textureApi) override {
        return std::unique_ptr<vulkan::IVulkanAllocator>(
            std::make_unique<FakeVulkanAllocator>(bufferApi, textureApi, adapter, device, allocationLifecycle));
    }

    std::vector<sparrow::vulkan::PhysicalDeviceInfo> devices;
    VkPhysicalDevice physicalDevice = reinterpret_cast<VkPhysicalDevice>(0x1);
    VkResult createResult = VK_SUCCESS;
    std::vector<std::string> enabledExtensions;
    bool dynamicRenderingEnabled = false;
    bool synchronization2Enabled = false;
    bool samplerAnisotropyEnabled = false;
    int createDeviceCalls = 0;
    std::vector<std::string>* allocationLifecycle = nullptr;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
