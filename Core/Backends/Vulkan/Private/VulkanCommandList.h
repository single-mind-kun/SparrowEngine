#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/CommandList.h>

#include "VulkanBuffer.h"
#include "VulkanCommandApi.h"
#include "VulkanDeviceApi.h"
#include "VulkanPipeline.h"

#include <memory>
#include <optional>

namespace sparrow::vulkan {

class VulkanTextureContext;
class VulkanDescriptorContext;
class VulkanSwapchainImages;
struct VulkanBindingSetStorage;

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
    VulkanCommandList(IVulkanCommandApi& api, IVulkanDeviceApi& deviceApi, VkDevice device, VulkanCommandPool& pool, VkCommandBuffer buffer,
        const VulkanTextureContext* textures, std::uint32_t maxColorAttachments, const VulkanDescriptorContext* descriptors,
        const VulkanBufferContext* buffers, const VulkanSwapchainImages* swapchainImages);
    ~VulkanCommandList() override;

    sparrow::Result<void> Reset() override;
    sparrow::Result<void> Begin() override;
    sparrow::Result<void> End() override;
    sparrow::rhi::CommandListState State() const override;

    sparrow::Result<void> BeginRendering(const sparrow::rhi::RenderingTarget& target) override;
    Result<void> BeginRendering(const rhi::RenderingDesc& desc) override;
    sparrow::Result<void> EndRendering() override;
    sparrow::Result<void> BindPipeline(const sparrow::rhi::IGraphicsPipeline* pipeline) override;
    Result<void> BindResourceSet(std::uint32_t index, const rhi::IResourceBindingSet& set,
        const std::vector<std::uint32_t>& offsets) override;
    sparrow::Result<void> BindVertexBuffer(std::uint32_t binding, const sparrow::rhi::IBuffer* buffer, std::uint64_t offset) override;
    sparrow::Result<void> Draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) override;
    sparrow::Result<void> TransitionColorAttachment(void* image, bool toRender) override;
    Result<void> Barrier(const rhi::ResourceBarrierBatch& batch) override;

    void MarkPending();
    std::weak_ptr<rhi::CommandListState> CompletionState() const { return state_; }
    VkCommandBuffer Handle() const { return buffer_; }
    const VulkanSwapchainImages* Owner() const { return swapchainImages_; }
    const rhi::detail::ResourceStateChanges& StateChanges() const { return stateChanges_; }

private:
    void RecordRendering(const VkRenderingInfo& info);

    IVulkanCommandApi& api_;
    IVulkanDeviceApi& deviceApi_;
    VkDevice device_;
    VulkanCommandPool& pool_;
    VkCommandBuffer buffer_ = VK_NULL_HANDLE;
    std::shared_ptr<rhi::CommandListState> state_ = std::make_shared<rhi::CommandListState>(rhi::CommandListState::Initial);
    bool insideRendering_ = false;
    const VulkanTextureContext* textures_;
    const VulkanBufferContext* buffers_;
    const VulkanSwapchainImages* swapchainImages_;
    std::uint32_t maxColorAttachments_;
    std::optional<rhi::AttachmentFormats> activeFormats_;
    std::optional<rhi::AttachmentFormats> boundFormats_;
    const VulkanDescriptorContext* descriptors_;
    VkPipelineLayout activeLayout_ = VK_NULL_HANDLE;
    std::vector<rhi::BindingLayoutDesc> setLayouts_;
    std::vector<bool> setsBound_;
    std::vector<std::shared_ptr<const VulkanBindingSetStorage>> retainedSets_;
    rhi::detail::ResourceStateChanges stateChanges_;
};

}  // namespace sparrow::vulkan
