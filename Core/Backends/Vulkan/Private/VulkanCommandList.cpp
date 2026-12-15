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

}  // namespace sparrow::vulkan
