#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Device.h>

#include "QueuePlanner.h"
#include "VulkanCommandApi.h"
#include "VulkanCommandList.h"
#include "VulkanDeviceApi.h"
#include "VulkanQueue.h"
#include "VulkanSynchronization.h"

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
        IVulkanCommandApi& commandApi,
        const PhysicalDeviceInfo& info,
        const QueuePlan& plan);

    ~VulkanDevice() override;

    std::unique_ptr<VulkanQueue> CreateGraphicsQueue();
    std::unique_ptr<VulkanQueue> CreatePresentQueue();

    sparrow::Result<std::unique_ptr<sparrow::rhi::ICommandList>> CreateCommandList() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IFence>> CreateFence() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::ISemaphore>> CreateBinarySemaphore() override;

    VkDevice Handle() const { return device_; }

private:
    VulkanDevice(IVulkanDeviceApi& api, IVulkanCommandApi& commandApi, VkDevice device, VkQueue graphicsQueue, VkQueue presentQueue, std::uint32_t graphicsFamily);

    IVulkanDeviceApi& api_;
    IVulkanCommandApi& commandApi_;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    std::shared_ptr<std::atomic<bool>> alive_;
    std::unique_ptr<VulkanCommandPool> commandPool_;
};

}  // namespace sparrow::vulkan
