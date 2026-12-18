#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/CommandList.h>
#include <Sparrow/RHI/Synchronization.h>

#include "VulkanCommandApi.h"

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace sparrow::vulkan {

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
    void ReserveAssociations(std::size_t additional) { commands_.reserve(commands_.size() + additional); }
    void Associate(std::weak_ptr<rhi::CommandListState> state) { commands_.push_back(std::move(state)); }

private:
    IVulkanCommandApi& api_;
    VkDevice device_;
    VkFence fence_ = VK_NULL_HANDLE;
    bool signaled_ = false;
    std::vector<std::weak_ptr<rhi::CommandListState>> commands_;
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
