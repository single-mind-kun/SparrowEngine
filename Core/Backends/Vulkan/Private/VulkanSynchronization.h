#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Synchronization.h>

#include "VulkanCommandApi.h"

#include <cstdint>
#include <vector>

namespace sparrow::vulkan {

class VulkanCommandList;

// Fence：带超时等待、状态查询与重置。
class VulkanFence : public sparrow::rhi::IFence {
public:
    VulkanFence(IVulkanCommandApi& api, VkDevice device, VkFence fence);
    ~VulkanFence() override;

    sparrow::rhi::FenceWaitStatus Wait(std::uint64_t timeoutNs) override;
    bool IsSignaled() const override;
    sparrow::Result<void> Reset() override;
    bool IsValid() const override;

    VkFence Handle() const { return fence_; }
    void Associate(VulkanCommandList* command) { commands_.push_back(command); }

private:
    IVulkanCommandApi& api_;
    VkDevice device_;
    VkFence fence_ = VK_NULL_HANDLE;
    bool signaled_ = false;
    std::vector<VulkanCommandList*> commands_;
};

// Semaphore：仅 RAII handle。
class VulkanSemaphore : public sparrow::rhi::ISemaphore {
public:
    VulkanSemaphore(IVulkanCommandApi& api, VkDevice device, VkSemaphore semaphore);
    ~VulkanSemaphore() override;

    VkSemaphore Handle() const { return semaphore_; }

private:
    IVulkanCommandApi& api_;
    VkDevice device_;
    VkSemaphore semaphore_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
