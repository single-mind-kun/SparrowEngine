#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/CommandList.h>

#include "VulkanCommandApi.h"

#include <memory>

namespace sparrow::vulkan {

// Command Pool owner：持有 VkCommandPool，分配 primary command buffer。
class VulkanCommandPool {
public:
    VulkanCommandPool(const VulkanCommandPool&) = delete;
    VulkanCommandPool& operator=(const VulkanCommandPool&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanCommandPool>> Create(IVulkanCommandApi& api, VkDevice device, std::uint32_t graphicsFamily);

    ~VulkanCommandPool();

    VkCommandPool Handle() const { return pool_; }
    VkDevice Device() const { return device_; }
    IVulkanCommandApi& Api() const { return api_; }

private:
    VulkanCommandPool(IVulkanCommandApi& api, VkDevice device, VkCommandPool pool);

    IVulkanCommandApi& api_;
    VkDevice device_;
    VkCommandPool pool_ = VK_NULL_HANDLE;
};

// 命令列表：包装一个 primary VkCommandBuffer，实现 RHI 状态机。
class VulkanCommandList : public sparrow::rhi::ICommandList {
public:
    VulkanCommandList(IVulkanCommandApi& api, VkDevice device, VulkanCommandPool& pool, VkCommandBuffer buffer);
    ~VulkanCommandList() override;

    sparrow::Result<void> Reset() override;
    sparrow::Result<void> Begin() override;
    sparrow::Result<void> End() override;
    sparrow::rhi::CommandListState State() const override;

    void MarkPending();
    void MarkExecutable();
    VkCommandBuffer Handle() const { return buffer_; }

private:
    IVulkanCommandApi& api_;
    VkDevice device_;
    VulkanCommandPool& pool_;
    VkCommandBuffer buffer_ = VK_NULL_HANDLE;
    sparrow::rhi::CommandListState state_ = sparrow::rhi::CommandListState::Initial;
};

}  // namespace sparrow::vulkan
