#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Device.h>

#include "QueuePlanner.h"
#include "VulkanBuffer.h"
#include "VulkanBufferApi.h"
#include "VulkanCommandApi.h"
#include "VulkanCommandList.h"
#include "VulkanDeviceApi.h"
#include "VulkanQueue.h"
#include "VulkanSynchronization.h"

#include <atomic>
#include <memory>

namespace sparrow::vulkan {

// Logical Device owner：持有 VkDevice，创建 Queue/Command/Buffer 等对象。
class VulkanDevice : public sparrow::rhi::IDevice {
public:
    VulkanDevice(const VulkanDevice&) = delete;
    VulkanDevice& operator=(const VulkanDevice&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanDevice>> Create(
        IVulkanDeviceApi& api,
        IVulkanCommandApi& commandApi,
        IVulkanBufferApi& bufferApi,
        const PhysicalDeviceInfo& info,
        const QueuePlan& plan);

    ~VulkanDevice() override;

    std::unique_ptr<VulkanQueue> CreateGraphicsQueue();
    std::unique_ptr<VulkanQueue> CreatePresentQueue();

    sparrow::Result<std::unique_ptr<sparrow::rhi::ICommandList>> CreateCommandList() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IFence>> CreateFence() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::ISemaphore>> CreateBinarySemaphore() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IBuffer>> CreateBuffer(const sparrow::rhi::BufferDesc& desc) override;

    VkDevice Handle() const { return device_; }

private:
    VulkanDevice(IVulkanDeviceApi& api, IVulkanCommandApi& commandApi, IVulkanBufferApi& bufferApi, VkDevice device, VkQueue graphicsQueue, VkQueue presentQueue);

    IVulkanDeviceApi& api_;
    IVulkanCommandApi& commandApi_;
    IVulkanBufferApi& bufferApi_;
    VkDevice device_ = VK_NULL_HANDLE;
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    std::shared_ptr<std::atomic<bool>> alive_;
    std::unique_ptr<VulkanCommandPool> commandPool_;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkPhysicalDeviceMemoryProperties memoryProperties_{};
    std::uint64_t nonCoherentAtomSize_ = 1;
};

}  // namespace sparrow::vulkan
