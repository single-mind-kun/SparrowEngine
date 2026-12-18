#pragma once

#include "VulkanBufferApi.h"

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Buffer.h>

#include <memory>

namespace sparrow::vulkan {

template <typename Handle>
struct VulkanResourceAllocation {
    Handle resource = VK_NULL_HANDLE;
    void* memory = nullptr;
};

class IVulkanAllocator {
public:
    virtual ~IVulkanAllocator() = default;

    virtual Result<VulkanResourceAllocation<VkBuffer>> CreateBuffer(
        const VkBufferCreateInfo& info, rhi::MemoryAccess access) = 0;
    virtual Result<VulkanResourceAllocation<VkImage>> CreateImage(const VkImageCreateInfo& info) = 0;
    virtual void DestroyBuffer(VulkanResourceAllocation<VkBuffer> allocation) = 0;
    virtual void DestroyImage(VulkanResourceAllocation<VkImage> allocation) = 0;

    virtual VkResult Map(void* allocation, void** data) = 0;
    virtual VkResult Flush(void* allocation, VkDeviceSize offset, VkDeviceSize size) = 0;
    virtual void Unmap(void* allocation) = 0;
};

Result<std::unique_ptr<IVulkanAllocator>> CreateVulkanAllocator(
    VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device);

}  // namespace sparrow::vulkan
