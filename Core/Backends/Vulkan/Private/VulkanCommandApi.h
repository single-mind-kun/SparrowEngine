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
    virtual void CmdBeginRendering(VkCommandBuffer buffer, const VkRenderingInfo* info) = 0;
    virtual void CmdEndRendering(VkCommandBuffer buffer) = 0;
    virtual void CmdBindPipeline(VkCommandBuffer buffer, VkPipelineBindPoint point, VkPipeline pipeline) = 0;
    virtual void CmdBindDescriptorSet(VkCommandBuffer buffer, VkPipelineLayout layout, std::uint32_t index,
        VkDescriptorSet set, std::uint32_t count, const std::uint32_t* offsets) = 0;
    virtual void CmdBindVertexBuffers(VkCommandBuffer buffer, std::uint32_t first, std::uint32_t count, const VkBuffer* buffers, const VkDeviceSize* offsets) = 0;
    virtual void CmdDraw(VkCommandBuffer buffer, std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) = 0;
    virtual void CmdSetViewport(VkCommandBuffer buffer, std::uint32_t first, std::uint32_t count, const VkViewport* viewports) = 0;
    virtual void CmdSetScissor(VkCommandBuffer buffer, std::uint32_t first, std::uint32_t count, const VkRect2D* scissors) = 0;
    virtual void CmdPipelineBarrier(VkCommandBuffer buffer, VkPipelineStageFlags src, VkPipelineStageFlags dst, VkDependencyFlags deps, std::uint32_t memCount, const VkMemoryBarrier*, std::uint32_t bufCount, const VkBufferMemoryBarrier*, std::uint32_t imgCount, const VkImageMemoryBarrier*) = 0;
    virtual void CmdCopyBuffer(VkCommandBuffer cmd, VkBuffer source, VkBuffer target, const VkBufferCopy& region) = 0;
    virtual void CmdCopyBufferToImage(VkCommandBuffer cmd, VkBuffer source, VkImage target, const VkBufferImageCopy& region) = 0;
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
    void CmdBeginRendering(VkCommandBuffer buffer, const VkRenderingInfo* info) override { vkCmdBeginRendering(buffer, info); }
    void CmdEndRendering(VkCommandBuffer buffer) override { vkCmdEndRendering(buffer); }
    void CmdBindPipeline(VkCommandBuffer buffer, VkPipelineBindPoint point, VkPipeline pipeline) override { vkCmdBindPipeline(buffer, point, pipeline); }
    void CmdBindDescriptorSet(VkCommandBuffer buffer, VkPipelineLayout layout, std::uint32_t index,
        VkDescriptorSet set, std::uint32_t count, const std::uint32_t* offsets) override {
        vkCmdBindDescriptorSets(buffer, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, index, 1, &set, count, offsets);
    }
    void CmdBindVertexBuffers(VkCommandBuffer buffer, std::uint32_t first, std::uint32_t count, const VkBuffer* buffers, const VkDeviceSize* offsets) override { vkCmdBindVertexBuffers(buffer, first, count, buffers, offsets); }
    void CmdDraw(VkCommandBuffer buffer, std::uint32_t vertexCount, std::uint32_t instanceCount, std::uint32_t firstVertex, std::uint32_t firstInstance) override { vkCmdDraw(buffer, vertexCount, instanceCount, firstVertex, firstInstance); }
    void CmdSetViewport(VkCommandBuffer buffer, std::uint32_t first, std::uint32_t count, const VkViewport* viewports) override { vkCmdSetViewport(buffer, first, count, viewports); }
    void CmdSetScissor(VkCommandBuffer buffer, std::uint32_t first, std::uint32_t count, const VkRect2D* scissors) override { vkCmdSetScissor(buffer, first, count, scissors); }
    void CmdPipelineBarrier(VkCommandBuffer buffer, VkPipelineStageFlags src, VkPipelineStageFlags dst, VkDependencyFlags deps, std::uint32_t memCount, const VkMemoryBarrier* mem, std::uint32_t bufCount, const VkBufferMemoryBarrier* buf, std::uint32_t imgCount, const VkImageMemoryBarrier* img) override { vkCmdPipelineBarrier(buffer, src, dst, deps, memCount, mem, bufCount, buf, imgCount, img); }
    void CmdCopyBuffer(VkCommandBuffer cmd, VkBuffer source, VkBuffer target, const VkBufferCopy& region) override {
        vkCmdCopyBuffer(cmd, source, target, 1, &region);
    }
    void CmdCopyBufferToImage(VkCommandBuffer cmd, VkBuffer source, VkImage target, const VkBufferImageCopy& region) override {
        vkCmdCopyBufferToImage(cmd, source, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    }
};

}  // namespace sparrow::vulkan
