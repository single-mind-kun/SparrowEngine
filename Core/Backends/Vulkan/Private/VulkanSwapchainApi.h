#pragma once

#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>

namespace sparrow::vulkan {

// 可注入的 Vulkan swapchain 级调用面：把真实 loader 与单元测试 Fake 解耦。
class IVulkanSwapchainApi {
public:
    virtual ~IVulkanSwapchainApi() = default;

    virtual VkResult CreateSwapchainKHR(VkDevice device, const VkSwapchainCreateInfoKHR* info, VkSwapchainKHR* out) = 0;
    virtual void DestroySwapchainKHR(VkDevice device, VkSwapchainKHR swapchain) = 0;
    virtual VkResult GetSwapchainImagesKHR(VkDevice device, VkSwapchainKHR swapchain, std::uint32_t* count, VkImage* images) = 0;
    virtual VkResult CreateImageView(VkDevice device, const VkImageViewCreateInfo* info, VkImageView* out) = 0;
    virtual void DestroyImageView(VkDevice device, VkImageView view) = 0;
    virtual VkResult AcquireNextImageKHR(VkDevice device, VkSwapchainKHR swapchain, std::uint64_t timeout, VkSemaphore semaphore, VkFence fence, std::uint32_t* index) = 0;
    virtual VkResult QueuePresentKHR(VkQueue queue, const VkPresentInfoKHR* info) = 0;
    virtual VkResult CreateSemaphore(VkDevice device, const VkSemaphoreCreateInfo* info, VkSemaphore* out) = 0;
    virtual void DestroySemaphore(VkDevice device, VkSemaphore semaphore) = 0;
};

// 真实 Vulkan loader 实现。
class RealVulkanSwapchainApi : public IVulkanSwapchainApi {
public:
    VkResult CreateSwapchainKHR(VkDevice device, const VkSwapchainCreateInfoKHR* info, VkSwapchainKHR* out) override {
        return vkCreateSwapchainKHR(device, info, nullptr, out);
    }
    void DestroySwapchainKHR(VkDevice device, VkSwapchainKHR swapchain) override {
        vkDestroySwapchainKHR(device, swapchain, nullptr);
    }
    VkResult GetSwapchainImagesKHR(VkDevice device, VkSwapchainKHR swapchain, std::uint32_t* count, VkImage* images) override {
        return vkGetSwapchainImagesKHR(device, swapchain, count, images);
    }
    VkResult CreateImageView(VkDevice device, const VkImageViewCreateInfo* info, VkImageView* out) override {
        return vkCreateImageView(device, info, nullptr, out);
    }
    void DestroyImageView(VkDevice device, VkImageView view) override {
        vkDestroyImageView(device, view, nullptr);
    }
    VkResult AcquireNextImageKHR(VkDevice device, VkSwapchainKHR swapchain, std::uint64_t timeout, VkSemaphore semaphore, VkFence fence, std::uint32_t* index) override {
        return vkAcquireNextImageKHR(device, swapchain, timeout, semaphore, fence, index);
    }
    VkResult QueuePresentKHR(VkQueue queue, const VkPresentInfoKHR* info) override {
        return vkQueuePresentKHR(queue, info);
    }
    VkResult CreateSemaphore(VkDevice device, const VkSemaphoreCreateInfo* info, VkSemaphore* out) override {
        return vkCreateSemaphore(device, info, nullptr, out);
    }
    void DestroySemaphore(VkDevice device, VkSemaphore semaphore) override {
        vkDestroySemaphore(device, semaphore, nullptr);
    }
};

}  // namespace sparrow::vulkan
