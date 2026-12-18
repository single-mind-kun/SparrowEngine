#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/CommandList.h>

#include "VulkanBuffer.h"
#include "VulkanCommandApi.h"
#include "VulkanPipeline.h"

#include <memory>
#include <optional>

namespace sparrow::vulkan {

class VulkanTextureContext;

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
    VulkanCommandList(IVulkanCommandApi& api, VkDevice device, VulkanCommandPool& pool, VkCommandBuffer buffer,
        const VulkanTextureContext* textures = nullptr, std::uint32_t maxColorAttachments = 0);
    ~VulkanCommandList() override;

    sparrow::Result<void> Reset() override;
    sparrow::Result<void> Begin() override;
    sparrow::Result<void> End() override;
    sparrow::rhi::CommandListState State() const override;

    sparrow::Result<void> BeginRendering(const sparrow::rhi::RenderingTarget& target) override;
    Result<void> BeginRendering(const rhi::RenderingDesc& desc) override;
    sparrow::Result<void> EndRendering() override;
    sparrow::Result<void> BindPipeline(const sparrow::rhi::IGraphicsPipeline* pipeline) override;
    sparrow::Result<void> BindVertexBuffer(std::uint32_t binding, const sparrow::rhi::IBuffer* buffer, std::uint64_t offset) override;
    sparrow::Result<void> Draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) override;
    sparrow::Result<void> TransitionColorAttachment(void* image, bool toRender) override;

    void MarkPending();
    void MarkExecutable();
    VkCommandBuffer Handle() const { return buffer_; }

private:
    void RecordRendering(const VkRenderingInfo& info);

    IVulkanCommandApi& api_;
    VkDevice device_;
    VulkanCommandPool& pool_;
    VkCommandBuffer buffer_ = VK_NULL_HANDLE;
    sparrow::rhi::CommandListState state_ = sparrow::rhi::CommandListState::Initial;
    bool insideRendering_ = false;
    const VulkanTextureContext* textures_;
    std::uint32_t maxColorAttachments_;
    std::optional<rhi::AttachmentFormats> activeFormats_;
    std::optional<rhi::AttachmentFormats> boundFormats_;
};

}  // namespace sparrow::vulkan
