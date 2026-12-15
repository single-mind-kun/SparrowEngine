#pragma once

#include "VulkanSwapchainApi.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::test {

// CPU-only Vulkan swapchain 替身：记录调用并注入结果。
class FakeVulkanSwapchainApi : public sparrow::vulkan::IVulkanSwapchainApi {
public:
    VkResult CreateSwapchainKHR(VkDevice, const VkSwapchainCreateInfoKHR*, VkSwapchainKHR* out) override {
        events_.push_back("CreateSwapchain");
        *out = reinterpret_cast<VkSwapchainKHR>(0x1);
        return VK_SUCCESS;
    }

    void DestroySwapchainKHR(VkDevice, VkSwapchainKHR) override { events_.push_back("DestroySwapchain"); }

    VkResult GetSwapchainImagesKHR(VkDevice, VkSwapchainKHR, std::uint32_t* count, VkImage* images) override {
        if (images == nullptr) {
            *count = static_cast<std::uint32_t>(images_.size());
            return VK_SUCCESS;
        }
        for (std::size_t i = 0; i < images_.size(); ++i) {
            images[i] = images_[i];
        }
        *count = static_cast<std::uint32_t>(images_.size());
        return VK_SUCCESS;
    }

    VkResult CreateImageView(VkDevice, const VkImageViewCreateInfo*, VkImageView* out) override {
        const int index = createViewCalls++;
        events_.push_back("CreateView" + std::to_string(index));
        if (index == failViewIndex) {
            return VK_ERROR_OUT_OF_HOST_MEMORY;
        }
        *out = reinterpret_cast<VkImageView>(0x100 + index);
        return VK_SUCCESS;
    }

    void DestroyImageView(VkDevice, VkImageView view) override {
        const auto index = reinterpret_cast<std::uintptr_t>(view) - 0x100;
        events_.push_back("DestroyView" + std::to_string(index));
    }

    VkResult AcquireNextImageKHR(VkDevice, VkSwapchainKHR, std::uint64_t, VkSemaphore, VkFence, std::uint32_t* index) override {
        *index = acquireIndex;
        return acquireResult;
    }

    VkResult QueuePresentKHR(VkQueue, const VkPresentInfoKHR*) override { return presentResult; }

    VkResult CreateSemaphore(VkDevice, const VkSemaphoreCreateInfo*, VkSemaphore* out) override {
        *out = reinterpret_cast<VkSemaphore>(0x50);
        return VK_SUCCESS;
    }

    void DestroySemaphore(VkDevice, VkSemaphore) override {}

    std::vector<VkImage> images_;
    int failViewIndex = -1;
    int createViewCalls = 0;
    VkResult acquireResult = VK_SUCCESS;
    VkResult presentResult = VK_SUCCESS;
    std::uint32_t acquireIndex = 0;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
