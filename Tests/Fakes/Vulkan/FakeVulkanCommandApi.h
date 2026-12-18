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
    void CmdBeginRendering(VkCommandBuffer, const VkRenderingInfo*) override { events_.push_back("BeginRendering"); }
    void CmdEndRendering(VkCommandBuffer) override { events_.push_back("EndRendering"); }
    void CmdBindPipeline(VkCommandBuffer, VkPipelineBindPoint, VkPipeline) override { events_.push_back("BindPipeline"); }
    void CmdBindDescriptorSet(VkCommandBuffer, VkPipelineLayout, std::uint32_t, VkDescriptorSet, std::uint32_t count,
        const std::uint32_t* offsets) override {
        ++descriptorBinds;
        dynamicOffsets.clear();
        if (count != 0) {
            dynamicOffsets.assign(offsets, offsets + count);
        }
    }
    void CmdBindVertexBuffers(VkCommandBuffer, std::uint32_t, std::uint32_t, const VkBuffer*, const VkDeviceSize*) override { events_.push_back("BindVertexBuffer"); }
    void CmdDraw(VkCommandBuffer, std::uint32_t, std::uint32_t, std::uint32_t, std::uint32_t) override { events_.push_back("Draw"); }
    void CmdSetViewport(VkCommandBuffer, std::uint32_t, std::uint32_t, const VkViewport*) override { events_.push_back("SetViewport"); }
    void CmdSetScissor(VkCommandBuffer, std::uint32_t, std::uint32_t, const VkRect2D*) override { events_.push_back("SetScissor"); }
    void CmdPipelineBarrier2(VkCommandBuffer, const VkDependencyInfo& info) override {
        events_.push_back("PipelineBarrier2");
        for (std::uint32_t i = 0; i < info.bufferMemoryBarrierCount; ++i) {
            bufferBarriers.push_back(info.pBufferMemoryBarriers[i]);
        }
        for (std::uint32_t i = 0; i < info.imageMemoryBarrierCount; ++i) {
            imageBarriers.push_back(info.pImageMemoryBarriers[i]);
        }
    }
    void CmdCopyBuffer(VkCommandBuffer, VkBuffer, VkBuffer, const VkBufferCopy& region) override {
        bufferCopies.push_back(region);
    }
    void CmdCopyBufferToImage(VkCommandBuffer, VkBuffer, VkImage, const VkBufferImageCopy& region) override {
        imageCopies.push_back(region);
    }

    VkResult waitResult = VK_SUCCESS;
    VkResult submitResult = VK_SUCCESS;
    int allocateCalls = 0;
    int descriptorBinds = 0;
    std::vector<std::uint32_t> dynamicOffsets;
    std::vector<VkBufferCopy> bufferCopies;
    std::vector<VkBufferImageCopy> imageCopies;
    std::vector<VkBufferMemoryBarrier2> bufferBarriers;
    std::vector<VkImageMemoryBarrier2> imageBarriers;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
