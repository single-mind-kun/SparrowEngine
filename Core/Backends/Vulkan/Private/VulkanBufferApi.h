#pragma once

#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>

namespace sparrow::vulkan {

// 可注入的 Vulkan buffer 级调用面。
class IVulkanBufferApi {
public:
    virtual ~IVulkanBufferApi() = default;

    virtual VkResult CreateBuffer(VkDevice device, const VkBufferCreateInfo* info, VkBuffer* out) = 0;
    virtual void DestroyBuffer(VkDevice device, VkBuffer buffer) = 0;
    virtual void GetBufferMemoryRequirements(VkDevice device, VkBuffer buffer, VkMemoryRequirements* out) = 0;
    virtual VkResult AllocateMemory(VkDevice device, const VkMemoryAllocateInfo* info, VkDeviceMemory* out) = 0;
    virtual void FreeMemory(VkDevice device, VkDeviceMemory memory) = 0;
    virtual VkResult BindBufferMemory(VkDevice device, VkBuffer buffer, VkDeviceMemory memory, VkDeviceSize offset) = 0;
    virtual VkResult MapMemory(VkDevice device, VkDeviceMemory memory, VkDeviceSize offset, VkDeviceSize size, VkMemoryMapFlags flags, void** out) = 0;
    virtual void UnmapMemory(VkDevice device, VkDeviceMemory memory) = 0;
    virtual VkResult FlushMappedMemoryRanges(VkDevice device, std::uint32_t count, const VkMappedMemoryRange* ranges) = 0;
    virtual void GetPhysicalDeviceMemoryProperties(VkPhysicalDevice physicalDevice, VkPhysicalDeviceMemoryProperties* out) = 0;
    virtual void GetPhysicalDeviceProperties(VkPhysicalDevice physicalDevice, VkPhysicalDeviceProperties* out) = 0;
};

// 真实 Vulkan loader。
class RealVulkanBufferApi : public IVulkanBufferApi {
public:
    VkResult CreateBuffer(VkDevice device, const VkBufferCreateInfo* info, VkBuffer* out) override { return vkCreateBuffer(device, info, nullptr, out); }
    void DestroyBuffer(VkDevice device, VkBuffer buffer) override { vkDestroyBuffer(device, buffer, nullptr); }
    void GetBufferMemoryRequirements(VkDevice device, VkBuffer buffer, VkMemoryRequirements* out) override { vkGetBufferMemoryRequirements(device, buffer, out); }
    VkResult AllocateMemory(VkDevice device, const VkMemoryAllocateInfo* info, VkDeviceMemory* out) override { return vkAllocateMemory(device, info, nullptr, out); }
    void FreeMemory(VkDevice device, VkDeviceMemory memory) override { vkFreeMemory(device, memory, nullptr); }
    VkResult BindBufferMemory(VkDevice device, VkBuffer buffer, VkDeviceMemory memory, VkDeviceSize offset) override { return vkBindBufferMemory(device, buffer, memory, offset); }
    VkResult MapMemory(VkDevice device, VkDeviceMemory memory, VkDeviceSize offset, VkDeviceSize size, VkMemoryMapFlags flags, void** out) override { return vkMapMemory(device, memory, offset, size, flags, out); }
    void UnmapMemory(VkDevice device, VkDeviceMemory memory) override { vkUnmapMemory(device, memory); }
    VkResult FlushMappedMemoryRanges(VkDevice device, std::uint32_t count, const VkMappedMemoryRange* ranges) override { return vkFlushMappedMemoryRanges(device, count, ranges); }
    void GetPhysicalDeviceMemoryProperties(VkPhysicalDevice physicalDevice, VkPhysicalDeviceMemoryProperties* out) override { vkGetPhysicalDeviceMemoryProperties(physicalDevice, out); }
    void GetPhysicalDeviceProperties(VkPhysicalDevice physicalDevice, VkPhysicalDeviceProperties* out) override { vkGetPhysicalDeviceProperties(physicalDevice, out); }
};

}  // namespace sparrow::vulkan
