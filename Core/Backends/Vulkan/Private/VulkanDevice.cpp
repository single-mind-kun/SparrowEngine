#include "VulkanDevice.h"

#include <string>
#include <utility>
#include <vector>

namespace sparrow::vulkan {

sparrow::Result<std::unique_ptr<VulkanDevice>> VulkanDevice::Create(
    IVulkanDeviceApi& api,
    const PhysicalDeviceInfo& info,
    const QueuePlan& plan) {
    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    queueCreateInfos.reserve(plan.uniqueFamilies.size());
    const float priority = 1.0f;
    for (const auto familyIndex : plan.uniqueFamilies) {
        VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = familyIndex;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;
        queueCreateInfos.push_back(queueInfo);
    }

    VkPhysicalDeviceDynamicRenderingFeatures dynamicRendering{};
    dynamicRendering.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_FEATURES;
    dynamicRendering.dynamicRendering = VK_TRUE;

    const char* enabledExtensions[] = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.pNext = &dynamicRendering;
    createInfo.queueCreateInfoCount = static_cast<std::uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.enabledExtensionCount = 1;
    createInfo.ppEnabledExtensionNames = enabledExtensions;

    VkDevice device = VK_NULL_HANDLE;
    const VkResult result = api.CreateDevice(info.stableId, &createInfo, &device);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateDevice failed: " + std::to_string(result)}
            .WithContext("vkCreateDevice");
    }

    VkQueue graphicsQueue = VK_NULL_HANDLE;
    VkQueue presentQueue = VK_NULL_HANDLE;
    api.GetDeviceQueue(device, plan.graphicsFamily, 0, &graphicsQueue);
    api.GetDeviceQueue(device, plan.presentFamily, 0, &presentQueue);

    return std::unique_ptr<VulkanDevice>(new VulkanDevice(api, device, graphicsQueue, presentQueue));
}

VulkanDevice::VulkanDevice(IVulkanDeviceApi& api, VkDevice device, VkQueue graphicsQueue, VkQueue presentQueue)
    : api_(api),
      device_(device),
      graphicsQueue_(graphicsQueue),
      presentQueue_(presentQueue),
      alive_(std::make_shared<std::atomic<bool>>(true)) {}

VulkanDevice::~VulkanDevice() {
    if (device_ != VK_NULL_HANDLE) {
        api_.DeviceWaitIdle(device_);
        alive_->store(false);
        api_.DestroyDevice(device_);
        device_ = VK_NULL_HANDLE;
    }
}

std::unique_ptr<VulkanQueue> VulkanDevice::CreateGraphicsQueue() {
    return std::make_unique<VulkanQueue>(alive_, api_, graphicsQueue_);
}

std::unique_ptr<VulkanQueue> VulkanDevice::CreatePresentQueue() {
    return std::make_unique<VulkanQueue>(alive_, api_, presentQueue_);
}

}  // namespace sparrow::vulkan
