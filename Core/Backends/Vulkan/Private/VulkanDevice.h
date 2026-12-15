#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Device.h>

#include "QueuePlanner.h"
#include "VulkanDeviceApi.h"
#include "VulkanQueue.h"

#include <atomic>
#include <memory>

namespace sparrow::vulkan {

// Logical Device owner：持有 VkDevice，创建 Graphics/Present Queue 包装。
class VulkanDevice : public sparrow::rhi::IDevice {
public:
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanDevice>> Create(
        IVulkanDeviceApi& api,
        const PhysicalDeviceInfo& info,
        const QueuePlan& plan);

    ~VulkanDevice() override;

    std::unique_ptr<VulkanQueue> CreateGraphicsQueue();
    std::unique_ptr<VulkanQueue> CreatePresentQueue();

    VkDevice Handle() const { return device_; }

private:
    VulkanDevice(IVulkanDeviceApi& api, VkDevice device, VkQueue graphicsQueue, VkQueue presentQueue);

    IVulkanDeviceApi& api_;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    std::shared_ptr<std::atomic<bool>> alive_;
};

}  // namespace sparrow::vulkan
