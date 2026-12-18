#include "VulkanSynchronization.h"

#include <limits>
#include <string>

namespace sparrow::vulkan {

VulkanFence::VulkanFence(IVulkanCommandApi& api, VkDevice device, VkFence fence)
    : api_(api), device_(device), fence_(fence) {}

VulkanFence::~VulkanFence() {
    if (fence_ != VK_NULL_HANDLE) {
        if (!commands_.empty()) {
            (void)Wait(std::numeric_limits<std::uint64_t>::max());
        }
        api_.DestroyFence(device_, fence_);
        fence_ = VK_NULL_HANDLE;
    }
}

sparrow::rhi::FenceWaitStatus VulkanFence::Wait(std::uint64_t timeoutNs) {
    const VkResult result = api_.WaitForFences(device_, 1, &fence_, VK_TRUE, timeoutNs);
    switch (result) {
        case VK_SUCCESS:
            signaled_ = true;
            for (const auto& command : commands_) {
                if (auto state = command.lock()) {
                    *state = rhi::CommandListState::Executable;
                }
            }
            commands_.clear();
            return sparrow::rhi::FenceWaitStatus::Success;
        case VK_TIMEOUT:
            return sparrow::rhi::FenceWaitStatus::Timeout;
        default:
            return sparrow::rhi::FenceWaitStatus::Error;
    }
}

bool VulkanFence::IsSignaled() const {
    return signaled_;
}

sparrow::Result<void> VulkanFence::Reset() {
    if (!signaled_) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "cannot reset an unsignaled fence"}.WithContext("VulkanFence::Reset");
    }
    const VkResult result = api_.ResetFences(device_, 1, &fence_);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkResetFences failed"}.WithContext("vkResetFences");
    }
    signaled_ = false;
    return {};
}

bool VulkanFence::IsValid() const {
    return fence_ != VK_NULL_HANDLE;
}

VulkanSemaphore::VulkanSemaphore(IVulkanCommandApi& api, VkDevice device, VkSemaphore semaphore)
    : api_(api), device_(device), semaphore_(semaphore) {}

VulkanSemaphore::~VulkanSemaphore() {
    if (semaphore_ != VK_NULL_HANDLE) {
        api_.DestroySemaphore(device_, semaphore_);
        semaphore_ = VK_NULL_HANDLE;
    }
}

}  // namespace sparrow::vulkan
