#include "VulkanCommandList.h"

#include <string>

namespace sparrow::vulkan {

sparrow::Result<std::unique_ptr<VulkanCommandPool>> VulkanCommandPool::Create(IVulkanCommandApi& api, VkDevice device, std::uint32_t graphicsFamily) {
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.queueFamilyIndex = graphicsFamily;
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

    VkCommandPool pool = VK_NULL_HANDLE;
    const VkResult result = api.CreateCommandPool(device, &info, &pool);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateCommandPool failed: " + std::to_string(result)}
            .WithContext("vkCreateCommandPool");
    }
    return std::unique_ptr<VulkanCommandPool>(new VulkanCommandPool(api, device, pool));
}

VulkanCommandPool::VulkanCommandPool(IVulkanCommandApi& api, VkDevice device, VkCommandPool pool)
    : api_(api), device_(device), pool_(pool) {}

VulkanCommandPool::~VulkanCommandPool() {
    if (pool_ != VK_NULL_HANDLE) {
        api_.DestroyCommandPool(device_, pool_);
        pool_ = VK_NULL_HANDLE;
    }
}

VulkanCommandList::VulkanCommandList(IVulkanCommandApi& api, VkDevice device, VulkanCommandPool& pool, VkCommandBuffer buffer)
    : api_(api), device_(device), pool_(pool), buffer_(buffer) {}

VulkanCommandList::~VulkanCommandList() {
    if (buffer_ != VK_NULL_HANDLE) {
        api_.FreeCommandBuffers(device_, pool_.Handle(), 1, &buffer_);
        buffer_ = VK_NULL_HANDLE;
    }
}

sparrow::Result<void> VulkanCommandList::Reset() {
    if (state_ == sparrow::rhi::CommandListState::Recording || state_ == sparrow::rhi::CommandListState::Pending) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "cannot reset a recording or pending command list"}.WithContext("VulkanCommandList::Reset");
    }
    const VkResult result = api_.ResetCommandBuffer(buffer_, 0);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkResetCommandBuffer failed: " + std::to_string(result)}.WithContext("vkResetCommandBuffer");
    }
    state_ = sparrow::rhi::CommandListState::Initial;
    return {};
}

sparrow::Result<void> VulkanCommandList::Begin() {
    if (state_ != sparrow::rhi::CommandListState::Initial) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "command list is not in initial state"}.WithContext("VulkanCommandList::Begin");
    }
    VkCommandBufferBeginInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    const VkResult result = api_.BeginCommandBuffer(buffer_, &info);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkBeginCommandBuffer failed: " + std::to_string(result)}.WithContext("vkBeginCommandBuffer");
    }
    state_ = sparrow::rhi::CommandListState::Recording;
    return {};
}

sparrow::Result<void> VulkanCommandList::End() {
    if (state_ != sparrow::rhi::CommandListState::Recording) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "command list is not recording"}.WithContext("VulkanCommandList::End");
    }
    const VkResult result = api_.EndCommandBuffer(buffer_);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkEndCommandBuffer failed: " + std::to_string(result)}.WithContext("vkEndCommandBuffer");
    }
    state_ = sparrow::rhi::CommandListState::Executable;
    return {};
}

sparrow::rhi::CommandListState VulkanCommandList::State() const {
    return state_;
}

void VulkanCommandList::MarkPending() {
    state_ = sparrow::rhi::CommandListState::Pending;
}

void VulkanCommandList::MarkExecutable() {
    state_ = sparrow::rhi::CommandListState::Executable;
}

sparrow::Result<void> VulkanCommandList::BeginRendering(const sparrow::rhi::RenderingTarget& target) {
    if (state_ != sparrow::rhi::CommandListState::Recording || insideRendering_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording or already rendering"}.WithContext("VulkanCommandList::BeginRendering");
    }

    VkRenderingAttachmentInfo color{};
    color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    color.imageView = static_cast<VkImageView>(target.colorView);
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    for (int i = 0; i < 4; ++i) {
        color.clearValue.color.float32[i] = target.clearColor[i];
    }

    VkRenderingInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    info.renderArea = VkRect2D{0, 0, target.extent.width, target.extent.height};
    info.layerCount = 1;
    info.colorAttachmentCount = 1;
    info.pColorAttachments = &color;

    api_.CmdBeginRendering(buffer_, &info);

    VkViewport viewport{0.0f, 0.0f, static_cast<float>(target.extent.width), static_cast<float>(target.extent.height), 0.0f, 1.0f};
    api_.CmdSetViewport(buffer_, 0, 1, &viewport);
    VkRect2D scissor{0, 0, target.extent.width, target.extent.height};
    api_.CmdSetScissor(buffer_, 0, 1, &scissor);

    insideRendering_ = true;
    return {};
}

sparrow::Result<void> VulkanCommandList::EndRendering() {
    if (state_ != sparrow::rhi::CommandListState::Recording || !insideRendering_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not rendering"}.WithContext("VulkanCommandList::EndRendering");
    }
    api_.CmdEndRendering(buffer_);
    insideRendering_ = false;
    return {};
}

sparrow::Result<void> VulkanCommandList::BindPipeline(const sparrow::rhi::IGraphicsPipeline* pipeline) {
    if (state_ != sparrow::rhi::CommandListState::Recording) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("VulkanCommandList::BindPipeline");
    }
    const auto* vulkanPipeline = static_cast<const VulkanPipeline*>(pipeline);
    api_.CmdBindPipeline(buffer_, VK_PIPELINE_BIND_POINT_GRAPHICS, vulkanPipeline->Handle());
    return {};
}

sparrow::Result<void> VulkanCommandList::BindVertexBuffer(std::uint32_t binding, const sparrow::rhi::IBuffer* buffer, std::uint64_t offset) {
    if (state_ != sparrow::rhi::CommandListState::Recording) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "not recording"}.WithContext("VulkanCommandList::BindVertexBuffer");
    }
    const auto* vulkanBuffer = static_cast<const VulkanBuffer*>(buffer);
    VkBuffer handles[] = {vulkanBuffer->Handle()};
    VkDeviceSize offsets[] = {offset};
    api_.CmdBindVertexBuffers(buffer_, binding, 1, handles, offsets);
    return {};
}

sparrow::Result<void> VulkanCommandList::Draw(std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) {
    if (state_ != sparrow::rhi::CommandListState::Recording || !insideRendering_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "draw outside rendering"}.WithContext("VulkanCommandList::Draw");
    }
    api_.CmdDraw(buffer_, vertexCount, instanceCount, firstVertex, firstInstance);
    return {};
}

}  // namespace sparrow::vulkan
