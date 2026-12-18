#include "VulkanBuffer.h"

#include <cstring>
#include <string>
#include <utility>

namespace sparrow::vulkan {

struct VulkanBufferAllocation {
    VulkanBufferAllocation(IVulkanBufferApi& api, VkDevice device, std::shared_ptr<VulkanBufferContext> owner)
        : api(api), device(device), owner(std::move(owner)) {}

    ~VulkanBufferAllocation() {
        if (owner) {
            std::lock_guard<std::mutex> lock(owner->mutex_);
            owner->allocations_.erase(this);
            DestroyNative();
            return;
        }
        DestroyNative();
    }

    void DestroyNative() {
        if (buffer != VK_NULL_HANDLE) {
            api.DestroyBuffer(device, std::exchange(buffer, VK_NULL_HANDLE));
        }
        if (memory != VK_NULL_HANDLE) {
            api.FreeMemory(device, std::exchange(memory, VK_NULL_HANDLE));
        }
    }

    IVulkanBufferApi& api;
    VkDevice device;
    std::shared_ptr<VulkanBufferContext> owner;
    VkBuffer buffer = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
};

void VulkanBufferContext::Close() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto* allocation : allocations_) {
        allocation->DestroyNative();
    }
    allocations_.clear();
}

sparrow::Result<std::uint32_t> SelectMemoryType(std::uint32_t typeBits,
                                               const std::vector<VkMemoryType>& types,
                                               VkMemoryPropertyFlags required) {
    for (std::uint32_t i = 0; i < static_cast<std::uint32_t>(types.size()); ++i) {
        if ((typeBits & (1u << i)) && (types[i].propertyFlags & required) == required &&
            (types[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
            return i;
        }
    }
    for (std::uint32_t i = 0; i < static_cast<std::uint32_t>(types.size()); ++i) {
        if ((typeBits & (1u << i)) && (types[i].propertyFlags & required) == required) {
            return i;
        }
    }
    return sparrow::Error{sparrow::ErrorCode::NoCompatibleMemoryType, "no compatible host-visible memory type"}.WithContext("SelectMemoryType");
}

namespace {

VkBufferUsageFlags ToVkUsage(sparrow::rhi::BufferUsage usage) {
    VkBufferUsageFlags flags = 0;
    if ((usage & sparrow::rhi::BufferUsage::Vertex) != sparrow::rhi::BufferUsage::None) {
        flags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    }
    if ((usage & sparrow::rhi::BufferUsage::CopySrc) != sparrow::rhi::BufferUsage::None) {
        flags |= VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    }
    if ((usage & sparrow::rhi::BufferUsage::CopyDst) != sparrow::rhi::BufferUsage::None) {
        flags |= VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    }
    if ((usage & rhi::BufferUsage::Constant) != rhi::BufferUsage::None) {
        flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    }
    if ((usage & rhi::BufferUsage::Storage) != rhi::BufferUsage::None) {
        flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    }
    return flags;
}

}  // namespace

sparrow::Result<std::unique_ptr<VulkanBuffer>> VulkanBuffer::Create(
    IVulkanBufferApi& api,
    VkDevice device,
    const VkPhysicalDeviceMemoryProperties& memoryProperties,
    std::uint64_t nonCoherentAtomSize,
    const sparrow::rhi::BufferDesc& desc,
    std::shared_ptr<VulkanBufferContext> owner) {
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = desc.size;
    info.usage = ToVkUsage(desc.usage);
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    auto allocation = std::make_shared<VulkanBufferAllocation>(api, device, std::move(owner));
    VkBuffer buffer = VK_NULL_HANDLE;
    VkResult result = api.CreateBuffer(device, &info, &buffer);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateBuffer failed: " + std::to_string(result)}.WithContext("vkCreateBuffer");
    }
    allocation->buffer = buffer;

    VkMemoryRequirements requirements{};
    api.GetBufferMemoryRequirements(device, buffer, &requirements);

    std::vector<VkMemoryType> types(memoryProperties.memoryTypes, memoryProperties.memoryTypes + memoryProperties.memoryTypeCount);
    auto memoryType = SelectMemoryType(requirements.memoryTypeBits, types, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    if (!memoryType) {
        return memoryType.ErrorValue();
    }

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = requirements.size;
    allocInfo.memoryTypeIndex = memoryType.Value();

    VkDeviceMemory memory = VK_NULL_HANDLE;
    result = api.AllocateMemory(device, &allocInfo, &memory);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkAllocateMemory failed: " + std::to_string(result)}.WithContext("vkAllocateMemory");
    }
    allocation->memory = memory;

    result = api.BindBufferMemory(device, buffer, memory, 0);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkBindBufferMemory failed: " + std::to_string(result)}.WithContext("vkBindBufferMemory");
    }

    const bool coherent = (memoryProperties.memoryTypes[memoryType.Value()].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;
    if (allocation->owner) {
        std::lock_guard<std::mutex> lock(allocation->owner->mutex_);
        allocation->owner->allocations_.insert(allocation.get());
    }
    return std::unique_ptr<VulkanBuffer>(new VulkanBuffer(std::move(allocation), desc, coherent, nonCoherentAtomSize));
}

VulkanBuffer::VulkanBuffer(std::shared_ptr<VulkanBufferAllocation> allocation, rhi::BufferDesc desc, bool coherent, std::uint64_t atomSize)
    : allocation_(std::move(allocation)), desc_(desc), coherent_(coherent), atomSize_(atomSize) {}

VkBuffer VulkanBuffer::Handle() const { return allocation_->buffer; }

bool VulkanBuffer::BelongsTo(const VulkanBufferContext* owner) const {
    return Handle() != VK_NULL_HANDLE && allocation_->owner.get() == owner;
}

sparrow::Result<void> VulkanBuffer::Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) {
    if (Handle() == VK_NULL_HANDLE) {
        return Error{ErrorCode::InvalidHandle, "buffer belongs to a closed device"}.WithContext("VulkanBuffer::Upload");
    }
    if (offset > desc_.size || size > desc_.size - offset) {
        return sparrow::Error{sparrow::ErrorCode::OutOfRange, "upload out of range"}.WithContext("VulkanBuffer::Upload");
    }

    void* mapped = nullptr;
    const auto& allocation = *allocation_;
    VkResult result = allocation.api.MapMemory(allocation.device, allocation.memory, offset, size, 0, &mapped);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkMapMemory failed: " + std::to_string(result)}.WithContext("vkMapMemory");
    }
    std::memcpy(mapped, data, size);

    if (!coherent_) {
        const std::uint64_t alignedOffset = (offset / atomSize_) * atomSize_;
        const std::uint64_t end = offset + size;
        const std::uint64_t alignedEnd = ((end + atomSize_ - 1) / atomSize_) * atomSize_;
        VkMappedMemoryRange range{};
        range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range.memory = allocation.memory;
        range.offset = alignedOffset;
        range.size = alignedEnd - alignedOffset;
        allocation.api.FlushMappedMemoryRanges(allocation.device, 1, &range);
    }

    allocation.api.UnmapMemory(allocation.device, allocation.memory);
    return {};
}

}  // namespace sparrow::vulkan
