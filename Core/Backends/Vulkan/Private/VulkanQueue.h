#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Queue.h>
#include <Sparrow/RHI/Swapchain.h>

#include "VulkanDeviceApi.h"
#include "VulkanSwapchainApi.h"

#include <atomic>
#include <memory>

namespace sparrow::vulkan {

// RHI Queue 包装：不拥有原生 VkQueue，生命周期受所属 Device 约束。
class VulkanQueue : public sparrow::rhi::IQueue {
public:
    VulkanQueue(std::shared_ptr<std::atomic<bool>> alive, IVulkanDeviceApi& api, VkQueue queue);

    sparrow::Result<void> WaitIdle() override;

    sparrow::rhi::PresentStatus Present(IVulkanSwapchainApi& api, VkSwapchainKHR swapchain, std::uint32_t imageIndex, VkSemaphore waitSemaphore);

private:
    std::shared_ptr<std::atomic<bool>> alive_;
    IVulkanDeviceApi& api_;
    VkQueue queue_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
