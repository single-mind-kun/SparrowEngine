#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Swapchain.h>

#include "VulkanSwapchainApi.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace sparrow::vulkan {

// Swapchain owner：持有 VkSwapchainKHR 与 ImageView，不拥有交换图像。
class VulkanSwapchain : public sparrow::rhi::ISwapchain {
public:
    VulkanSwapchain(const VulkanSwapchain&) = delete;
    VulkanSwapchain& operator=(const VulkanSwapchain&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanSwapchain>> Create(
        IVulkanSwapchainApi& api,
        VkDevice device,
        VkSurfaceKHR surface,
        std::uint32_t graphicsFamily,
        std::uint32_t presentFamily,
        const sparrow::rhi::SwapchainDesc& desc);

    ~VulkanSwapchain() override;

    std::uint32_t ImageCount() const override { return static_cast<std::uint32_t>(views_.size()); }
    void* ColorView(std::uint32_t index) const override;
    void* ColorImage(std::uint32_t index) const override;
    sparrow::rhi::Extent2D Extent() const override { return desc_.extent; }
    const sparrow::rhi::SwapchainDesc& Description() const override { return desc_; }
    VkImageView ImageView(std::uint32_t index) const;
    VkImage Image(std::uint32_t index) const;
    VkSwapchainKHR Handle() const { return swapchain_; }
    IVulkanSwapchainApi& Api() const { return api_; }

    sparrow::rhi::AcquireResult Acquire(const sparrow::rhi::ISemaphore* signalSemaphore) override;
    sparrow::rhi::AcquireResult Acquire(IVulkanSwapchainApi& api, VkSemaphore semaphore);

private:
    VulkanSwapchain(IVulkanSwapchainApi& api, VkDevice device, VkSwapchainKHR swapchain, sparrow::rhi::SwapchainDesc desc);

    IVulkanSwapchainApi& api_;
    VkDevice device_;
    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    std::vector<VkImageView> views_;
    std::vector<VkImage> images_;
    sparrow::rhi::SwapchainDesc desc_;
};

}  // namespace sparrow::vulkan
