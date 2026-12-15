#include "VulkanQueue.h"

#include <string>

namespace sparrow::vulkan {

VulkanQueue::VulkanQueue(std::shared_ptr<std::atomic<bool>> alive, IVulkanDeviceApi& api, VkQueue queue)
    : alive_(std::move(alive)), api_(api), queue_(queue) {}

sparrow::Result<void> VulkanQueue::WaitIdle() {
    if (!alive_ || !alive_->load()) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "queue owner device is destroyed"}.WithContext("VulkanQueue::WaitIdle");
    }
    const VkResult result = api_.QueueWaitIdle(queue_);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkQueueWaitIdle failed: " + std::to_string(result)}
            .WithContext("vkQueueWaitIdle");
    }
    return {};
}

}  // namespace sparrow::vulkan
