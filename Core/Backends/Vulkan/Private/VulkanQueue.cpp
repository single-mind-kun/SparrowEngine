#include "VulkanQueue.h"

#include "VulkanSwapchain.h"

#include <string>
#include <vector>

namespace sparrow::vulkan {

VulkanQueue::VulkanQueue(std::shared_ptr<std::atomic<bool>> alive, std::shared_ptr<std::mutex> mutex,
    IVulkanDeviceApi& api, IVulkanCommandApi& commandApi, VkQueue queue, const VulkanSwapchainImages* owner)
    : alive_(std::move(alive)), mutex_(std::move(mutex)), api_(api), commandApi_(commandApi), queue_(queue), owner_(owner) {}

sparrow::Result<void> VulkanQueue::WaitIdle() {
    const std::lock_guard<std::mutex> lock(*mutex_);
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

sparrow::Result<void> VulkanQueue::Submit(const sparrow::rhi::QueueSubmitDesc& desc) {
    auto validation = sparrow::rhi::ValidateQueueSubmit(desc);
    if (!validation) {
        return validation.ErrorValue();
    }
    const std::lock_guard<std::mutex> lock(*mutex_);
    if (!alive_ || !alive_->load()) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "queue owner device is destroyed"}.WithContext("VulkanQueue::Submit");
    }

    std::vector<VkSemaphore> waitSemaphores;
    waitSemaphores.reserve(desc.waitSemaphores.size());
    for (const auto* semaphore : desc.waitSemaphores) {
        waitSemaphores.push_back(static_cast<const VulkanSemaphore*>(semaphore)->Handle());
    }

    std::vector<VkCommandBuffer> commandBuffers;
    commandBuffers.reserve(desc.commandLists.size());
    rhi::detail::ResourceStateChanges states;
    for (const auto* command : desc.commandLists) {
        const auto* native = dynamic_cast<const VulkanCommandList*>(command);
        if (native == nullptr || native->Owner() != owner_) {
            return Error{ErrorCode::InvalidHandle, "command list is from another device"}.WithContext("VulkanQueue::Submit");
        }
        if (auto merged = states.Append(native->StateChanges(), true); !merged) {
            return merged.ErrorValue();
        }
        commandBuffers.push_back(native->Handle());
    }

    std::vector<VkSemaphore> signalSemaphores;
    signalSemaphores.reserve(desc.signalSemaphores.size());
    for (const auto* semaphore : desc.signalSemaphores) {
        signalSemaphores.push_back(static_cast<const VulkanSemaphore*>(semaphore)->Handle());
    }

    std::vector<VkPipelineStageFlags> waitStages(waitSemaphores.size(), VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = static_cast<std::uint32_t>(waitSemaphores.size());
    submitInfo.pWaitSemaphores = waitSemaphores.empty() ? nullptr : waitSemaphores.data();
    submitInfo.pWaitDstStageMask = waitStages.empty() ? nullptr : waitStages.data();
    submitInfo.commandBufferCount = static_cast<std::uint32_t>(commandBuffers.size());
    submitInfo.pCommandBuffers = commandBuffers.data();
    submitInfo.signalSemaphoreCount = static_cast<std::uint32_t>(signalSemaphores.size());
    submitInfo.pSignalSemaphores = signalSemaphores.empty() ? nullptr : signalSemaphores.data();

    VkFence fence = VK_NULL_HANDLE;
    if (desc.completionFence != nullptr) {
        auto* completionFence = static_cast<VulkanFence*>(desc.completionFence);
        completionFence->ReserveAssociations(desc.commandLists.size());
        fence = completionFence->Handle();
    }

    const VkResult result = commandApi_.QueueSubmit(queue_, 1, &submitInfo, fence);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkQueueSubmit failed: " + std::to_string(result)}
            .WithContext("vkQueueSubmit");
    }
    states.Commit();

    for (const auto* command : desc.commandLists) {
        auto* vulkanCommand = const_cast<VulkanCommandList*>(static_cast<const VulkanCommandList*>(command));
        vulkanCommand->MarkPending();
        if (desc.completionFence != nullptr) {
            static_cast<VulkanFence*>(desc.completionFence)->Associate(vulkanCommand->CompletionState());
        }
    }
    return {};
}

sparrow::rhi::PresentStatus VulkanQueue::Present(const sparrow::rhi::ISwapchain* swapchain, std::uint32_t imageIndex, const sparrow::rhi::ISemaphore* waitSemaphore) {
    const auto* vulkanSwapchain = static_cast<const VulkanSwapchain*>(swapchain);
    VkSemaphore vkSemaphore = VK_NULL_HANDLE;
    if (waitSemaphore != nullptr) {
        vkSemaphore = static_cast<const VulkanSemaphore*>(waitSemaphore)->Handle();
    }
    return Present(vulkanSwapchain->Api(), vulkanSwapchain->Handle(), imageIndex, vkSemaphore);
}

sparrow::rhi::PresentStatus VulkanQueue::Present(IVulkanSwapchainApi& api, VkSwapchainKHR swapchain, std::uint32_t imageIndex, VkSemaphore waitSemaphore) {
    const std::lock_guard<std::mutex> lock(*mutex_);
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
