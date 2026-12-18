#pragma once

#include "VulkanBufferApi.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::test {

// CPU-only Vulkan buffer 替身。
class FakeVulkanBufferApi : public sparrow::vulkan::IVulkanBufferApi {
public:
    VkResult CreateBuffer(VkDevice, const VkBufferCreateInfo* info, VkBuffer* out) override {
        events_.push_back("CreateBuffer");
        lastUsage = info->usage;
        *out = reinterpret_cast<VkBuffer>(0x1);
        return VK_SUCCESS;
    }
    void DestroyBuffer(VkDevice, VkBuffer) override { events_.push_back("DestroyBuffer"); }
    void GetBufferMemoryRequirements(VkDevice, VkBuffer, VkMemoryRequirements* out) override {
        out->size = 1024;
        out->memoryTypeBits = memoryTypeBits;
        out->alignment = 1;
    }
    VkResult AllocateMemory(VkDevice, const VkMemoryAllocateInfo*, VkDeviceMemory* out) override {
        events_.push_back("AllocateMemory");
        *out = reinterpret_cast<VkDeviceMemory>(0x2);
        return VK_SUCCESS;
    }
    void FreeMemory(VkDevice, VkDeviceMemory) override { events_.push_back("FreeMemory"); }
    VkResult BindBufferMemory(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize) override { return VK_SUCCESS; }
    VkResult MapMemory(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkMemoryMapFlags, void** out) override {
        ++mapCalls;
        *out = mappedStorage.data();
        return VK_SUCCESS;
    }
    void UnmapMemory(VkDevice, VkDeviceMemory) override {}
    VkResult FlushMappedMemoryRanges(VkDevice, std::uint32_t, const VkMappedMemoryRange* ranges) override {
        flushOffset = ranges[0].offset;
        flushSize = ranges[0].size;
        return VK_SUCCESS;
    }
    void GetPhysicalDeviceMemoryProperties(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties* out) override {
        *out = memoryProperties;
    }
    void GetPhysicalDeviceProperties(VkPhysicalDevice, VkPhysicalDeviceProperties* out) override {
        out->limits.nonCoherentAtomSize = atomSize;
        out->limits.maxColorAttachments = 8;
        out->limits.minUniformBufferOffsetAlignment = constantBufferAlignment;
        out->limits.minStorageBufferOffsetAlignment = storageBufferAlignment;
        out->limits.maxUniformBufferRange = constantBufferMaxRange;
        out->limits.maxStorageBufferRange = storageBufferMaxRange;
        out->limits.maxBoundDescriptorSets = 4;
        out->limits.maxPushConstantsSize = 128;
    }

    std::vector<std::byte> mappedStorage = std::vector<std::byte>(4096);
    VkPhysicalDeviceMemoryProperties memoryProperties{};
    std::uint32_t memoryTypeBits = 0b110;
    std::uint64_t atomSize = 1;
    VkDeviceSize constantBufferAlignment = 1;
    VkDeviceSize storageBufferAlignment = 1;
    std::uint32_t constantBufferMaxRange = 65536;
    std::uint32_t storageBufferMaxRange = 1u << 27;
    VkBufferUsageFlags lastUsage = 0;
    int mapCalls = 0;
    std::uint64_t flushOffset = 0;
    std::uint64_t flushSize = 0;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
