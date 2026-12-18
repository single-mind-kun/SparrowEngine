#pragma once

#include "VulkanBufferApi.h"

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::test {

// CPU-only Vulkan buffer 替身。
class FakeVulkanBufferApi : public sparrow::vulkan::IVulkanBufferApi {
public:
    VkResult CreateBuffer(VkDevice, const VkBufferCreateInfo*, VkBuffer* out) override {
        events_.push_back("CreateBuffer");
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
    }

    std::vector<std::byte> mappedStorage = std::vector<std::byte>(4096);
    VkPhysicalDeviceMemoryProperties memoryProperties{};
    std::uint32_t memoryTypeBits = 0b110;
    std::uint64_t atomSize = 1;
    int mapCalls = 0;
    std::uint64_t flushOffset = 0;
    std::uint64_t flushSize = 0;
    std::vector<std::string> events_;
};

}  // namespace sparrow::test
