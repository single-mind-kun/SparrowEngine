#pragma once

#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>

namespace sparrow::vulkan {

// 可注入的 Vulkan command/sync 调用面。
class IVulkanCommandApi {
public:
    virtual ~IVulkanCommandApi() = default;

    virtual VkResult CreateCommandPool(VkDevice device, const VkCommandPoolCreateInfo* info, VkCommandPool* out) = 0;
    virtual void DestroyCommandPool(VkDevice device, VkCommandPool pool) = 0;
    virtual VkResult AllocateCommandBuffers(VkDevice device, const VkCommandBufferAllocateInfo* info, VkCommandBuffer* out) = 0;
    virtual void FreeCommandBuffers(VkDevice device, VkCommandPool pool, std::uint32_t count, const VkCommandBuffer* buffers) = 0;
    virtual VkResult ResetCommandBuffer(VkCommandBuffer buffer, VkCommandBufferResetFlags flags) = 0;
    virtual VkResult BeginCommandBuffer(VkCommandBuffer buffer, const VkCommandBufferBeginInfo* info) = 0;
    virtual VkResult EndCommandBuffer(VkCommandBuffer buffer) = 0;
    virtual VkResult CreateFence(VkDevice device, const VkFenceCreateInfo* info, VkFence* out) = 0;
    virtual void DestroyFence(VkDevice device, VkFence fence) = 0;
    virtual VkResult WaitForFences(VkDevice device, std::uint32_t count, const VkFence* fences, VkBool32 waitAll, std::uint64_t timeout) = 0;
    virtual VkResult GetFenceStatus(VkDevice device, VkFence fence) = 0;
    virtual VkResult ResetFences(VkDevice device, std::uint32_t count, const VkFence* fences) = 0;
    virtual VkResult CreateBinarySemaphore(VkDevice device, const VkSemaphoreCreateInfo* info, VkSemaphore* out) = 0;
    virtual void DestroySemaphore(VkDevice device, VkSemaphore semaphore) = 0;
    virtual VkResult QueueSubmit(VkQueue queue, std::uint32_t count, const VkSubmitInfo* submits, VkFence fence) = 0;
};

// 真实 Vulkan loader。
class RealVulkanCommandApi : public IVulkanCommandApi {
public:
    VkResult CreateCommandPool(VkDevice device, const VkCommandPoolCreateInfo* info, VkCommandPool* out) override { return vkCreateCommandPool(device, info, nullptr, out); }
    void DestroyCommandPool(VkDevice device, VkCommandPool pool) override { vkDestroyCommandPool(device, pool, nullptr); }
    VkResult AllocateCommandBuffers(VkDevice device, const VkCommandBufferAllocateInfo* info, VkCommandBuffer* out) override { return vkAllocateCommandBuffers(device, info, out); }
    void FreeCommandBuffers(VkDevice device, VkCommandPool pool, std::uint32_t count, const VkCommandBuffer* buffers) override { vkFreeCommandBuffers(device, pool, count, buffers); }
    VkResult ResetCommandBuffer(VkCommandBuffer buffer, VkCommandBufferResetFlags flags) override { return vkResetCommandBuffer(buffer, flags); }
    VkResult BeginCommandBuffer(VkCommandBuffer buffer, const VkCommandBufferBeginInfo* info) override { return vkBeginCommandBuffer(buffer, info); }
    VkResult EndCommandBuffer(VkCommandBuffer buffer) override { return vkEndCommandBuffer(buffer); }
    VkResult CreateFence(VkDevice device, const VkFenceCreateInfo* info, VkFence* out) override { return vkCreateFence(device, info, nullptr, out); }
    void DestroyFence(VkDevice device, VkFence fence) override { vkDestroyFence(device, fence, nullptr); }
    VkResult WaitForFences(VkDevice device, std::uint32_t count, const VkFence* fences, VkBool32 waitAll, std::uint64_t timeout) override { return vkWaitForFences(device, count, fences, waitAll, timeout); }
    VkResult GetFenceStatus(VkDevice device, VkFence fence) override { return vkGetFenceStatus(device, fence); }
    VkResult ResetFences(VkDevice device, std::uint32_t count, const VkFence* fences) override { return vkResetFences(device, count, fences); }
    VkResult CreateBinarySemaphore(VkDevice device, const VkSemaphoreCreateInfo* info, VkSemaphore* out) override { return vkCreateSemaphore(device, info, nullptr, out); }
    void DestroySemaphore(VkDevice device, VkSemaphore semaphore) override { vkDestroySemaphore(device, semaphore, nullptr); }
    VkResult QueueSubmit(VkQueue queue, std::uint32_t count, const VkSubmitInfo* submits, VkFence fence) override { return vkQueueSubmit(queue, count, submits, fence); }
};

}  // namespace sparrow::vulkan
