#include "VulkanAllocator.h"

#define VMA_IMPLEMENTATION
#define VMA_VULKAN_VERSION 1003000
#define VMA_DYNAMIC_VULKAN_FUNCTIONS 0
#include <vk_mem_alloc.h>

#include <string>

namespace sparrow::vulkan {
namespace {

Error AllocationError(const char* operation, VkResult result) {
    return Error{ErrorCode::BackendFailure, std::string(operation) + " failed: " + std::to_string(result)}
        .WithContext(operation);
}

class VulkanAllocator final : public IVulkanAllocator {
public:
    ~VulkanAllocator() override {
        if (allocator != VK_NULL_HANDLE) {
            vmaDestroyAllocator(allocator);
        }
    }

    Result<VulkanResourceAllocation<VkBuffer>> CreateBuffer(
        const VkBufferCreateInfo& info, rhi::MemoryAccess access) override {
        VmaAllocationCreateInfo policy{};
        policy.usage = VMA_MEMORY_USAGE_AUTO;
        if (access == rhi::MemoryAccess::CpuToGpu) {
            policy.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
        } else {
            policy.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        }
        VulkanResourceAllocation<VkBuffer> allocation;
        VmaAllocation memory = VK_NULL_HANDLE;
        const auto result = vmaCreateBuffer(allocator, &info, &policy, &allocation.resource, &memory, nullptr);
        if (result != VK_SUCCESS) {
            return AllocationError("vmaCreateBuffer", result);
        }
        allocation.memory = memory;
        return allocation;
    }

    Result<VulkanResourceAllocation<VkImage>> CreateImage(const VkImageCreateInfo& info) override {
        VmaAllocationCreateInfo policy{};
        policy.usage = VMA_MEMORY_USAGE_AUTO;
        policy.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        VulkanResourceAllocation<VkImage> allocation;
        VmaAllocation memory = VK_NULL_HANDLE;
        const auto result = vmaCreateImage(allocator, &info, &policy, &allocation.resource, &memory, nullptr);
        if (result != VK_SUCCESS) {
            return AllocationError("vmaCreateImage", result);
        }
        allocation.memory = memory;
        return allocation;
    }

    void DestroyBuffer(VulkanResourceAllocation<VkBuffer> allocation) override {
        vmaDestroyBuffer(allocator, allocation.resource, static_cast<VmaAllocation>(allocation.memory));
    }

    void DestroyImage(VulkanResourceAllocation<VkImage> allocation) override {
        vmaDestroyImage(allocator, allocation.resource, static_cast<VmaAllocation>(allocation.memory));
    }

    VkResult Map(void* allocation, void** data) override {
        return vmaMapMemory(allocator, static_cast<VmaAllocation>(allocation), data);
    }

    VkResult Flush(void* allocation, VkDeviceSize offset, VkDeviceSize size) override {
        return vmaFlushAllocation(allocator, static_cast<VmaAllocation>(allocation), offset, size);
    }

    void Unmap(void* allocation) override {
        vmaUnmapMemory(allocator, static_cast<VmaAllocation>(allocation));
    }

    VmaAllocator allocator = VK_NULL_HANDLE;
};

}  // namespace

Result<std::unique_ptr<IVulkanAllocator>> CreateVulkanAllocator(
    VkInstance instance, VkPhysicalDevice physicalDevice, VkDevice device) {
    if (instance == VK_NULL_HANDLE || physicalDevice == VK_NULL_HANDLE || device == VK_NULL_HANDLE) {
        return Error{ErrorCode::InvalidHandle, "Vulkan allocation requires instance, adapter, and device handles"}
            .WithContext("CreateVulkanAllocator");
    }
    VmaAllocatorCreateInfo info{};
    info.instance = instance;
    info.physicalDevice = physicalDevice;
    info.device = device;
    info.vulkanApiVersion = VK_API_VERSION_1_3;

    auto allocator = std::make_unique<VulkanAllocator>();
    const auto result = vmaCreateAllocator(&info, &allocator->allocator);
    if (result != VK_SUCCESS) {
        return AllocationError("vmaCreateAllocator", result);
    }
    return std::unique_ptr<IVulkanAllocator>(std::move(allocator));
}

}  // namespace sparrow::vulkan
