#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Queue.h>
#include <Sparrow/RHI/QueueSubmit.h>
#include <Sparrow/RHI/Swapchain.h>

#include "VulkanCommandApi.h"
#include "VulkanCommandList.h"
#include "VulkanDeviceApi.h"
#include "VulkanSwapchainApi.h"
#include "VulkanSynchronization.h"

#include <atomic>
#include <memory>
#include <mutex>

namespace sparrow::vulkan {

// RHI Queue 包装：不拥有原生 VkQueue，生命周期受所属 Device 约束。
class VulkanQueue : public sparrow::rhi::IQueue {
public:
    VulkanQueue(std::shared_ptr<std::atomic<bool>> alive, std::shared_ptr<std::mutex> mutex,
        IVulkanDeviceApi& api, IVulkanCommandApi& commandApi, VkQueue queue, const VulkanSwapchainImages* owner);

    sparrow::Result<void> WaitIdle() override;
    sparrow::Result<void> Submit(const sparrow::rhi::QueueSubmitDesc& desc) override;
    sparrow::rhi::PresentStatus Present(const sparrow::rhi::ISwapchain* swapchain, std::uint32_t imageIndex, const sparrow::rhi::ISemaphore* waitSemaphore) override;

    sparrow::rhi::PresentStatus Present(IVulkanSwapchainApi& api, VkSwapchainKHR swapchain, std::uint32_t imageIndex, VkSemaphore waitSemaphore);

private:
    std::shared_ptr<std::atomic<bool>> alive_;
    std::shared_ptr<std::mutex> mutex_;
    IVulkanDeviceApi& api_;
    IVulkanCommandApi& commandApi_;
    VkQueue queue_ = VK_NULL_HANDLE;
    const VulkanSwapchainImages* owner_;
};

}  // namespace sparrow::vulkan
