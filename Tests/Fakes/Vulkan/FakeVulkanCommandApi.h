#pragma once

#include "VulkanCommandApi.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::test {

// CPU-only Vulkan command/sync 替身。
class FakeVulkanCommandApi : public sparrow::vulkan::IVulkanCommandApi {
public:
    VkResult CreateCommandPool(VkDevice, const VkCommandPoolCreateInfo*, VkCommandPool* out) override {
        events_.push_back("CreatePool");
        *out = reinterpret_cast<VkCommandPool>(0x1);
        return VK_SUCCESS;
    }
    void DestroyCommandPool(VkDevice, VkCommandPool) override { events_.push_back("DestroyPool"); }
    VkResult AllocateCommandBuffers(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer* out) override {
        events_.push_back("AllocateBuffer");
        *out = reinterpret_cast<VkCommandBuffer>(0x100 + allocateCalls++);
        return VK_SUCCESS;
    }
    void FreeCommandBuffers(VkDevice, VkCommandPool, std::uint32_t, const VkCommandBuffer*) override { events_.push_back("FreeBuffer"); }
    VkResult ResetCommandBuffer(VkCommandBuffer, VkCommandBufferResetFlags) override { events_.push_back("ResetBuffer"); return VK_SUCCESS; }
    VkResult BeginCommandBuffer(VkCommandBuffer, const VkCommandBufferBeginInfo*) override { events_.push_back("BeginBuffer"); return VK_SUCCESS; }
    VkResult EndCommandBuffer(VkCommandBuffer) override { events_.push_back("EndBuffer"); return VK_SUCCESS; }
    VkResult CreateFence(VkDevice, const VkFenceCreateInfo*, VkFence* out) override { *out = reinterpret_cast<VkFence>(0x2); return VK_SUCCESS; }
    void DestroyFence(VkDevice, VkFence) override {}
    VkResult WaitForFences(VkDevice, std::uint32_t, const VkFence*, VkBool32, std::uint64_t) override { return waitResult; }
    VkResult GetFenceStatus(VkDevice, VkFence) override { return VK_SUCCESS; }
    VkResult ResetFences(VkDevice, std::uint32_t, const VkFence*) override { return VK_SUCCESS; }
    VkResult CreateBinarySemaphore(VkDevice, const VkSemaphoreCreateInfo*, VkSemaphore* out) override { *out = reinterpret_cast<VkSemaphore>(0x3); return VK_SUCCESS; }
    void DestroySemaphore(VkDevice, VkSemaphore) override {}
    VkResult QueueSubmit(VkQueue, std::uint32_t, const VkSubmitInfo*, VkFence) override { events_.push_back("Submit"); return submitResult; }

    VkResult waitResult = VK_SUCCESS;
    VkResult submitResult = VK_SUCCESS;
    int allocateCalls = 0;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
