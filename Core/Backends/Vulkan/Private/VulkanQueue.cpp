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

sparrow::rhi::PresentStatus VulkanQueue::Present(IVulkanSwapchainApi& api, VkSwapchainKHR swapchain, std::uint32_t imageIndex, VkSemaphore waitSemaphore) {
    if (!alive_ || !alive_->load()) {
        return sparrow::rhi::PresentStatus::Error;
    }

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &waitSemaphore;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain;
    presentInfo.pImageIndices = &imageIndex;

    const VkResult result = api.QueuePresentKHR(queue_, &presentInfo);
    switch (result) {
        case VK_SUCCESS:
            return sparrow::rhi::PresentStatus::Success;
        case VK_SUBOPTIMAL_KHR:
            return sparrow::rhi::PresentStatus::Suboptimal;
        case VK_ERROR_OUT_OF_DATE_KHR:
            return sparrow::rhi::PresentStatus::OutOfDate;
        default:
            return sparrow::rhi::PresentStatus::Error;
    }
}

}  // namespace sparrow::vulkan
