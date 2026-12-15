#include "VulkanBuffer.h"

#include <cstring>
#include <string>

namespace sparrow::vulkan {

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
    return flags;
}

}  // namespace

sparrow::Result<std::unique_ptr<VulkanBuffer>> VulkanBuffer::Create(
    IVulkanBufferApi& api,
    VkDevice device,
    const VkPhysicalDeviceMemoryProperties& memoryProperties,
    std::uint64_t nonCoherentAtomSize,
    const sparrow::rhi::BufferDesc& desc) {
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = desc.size;
    info.usage = ToVkUsage(desc.usage);
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkBuffer buffer = VK_NULL_HANDLE;
    VkResult result = api.CreateBuffer(device, &info, &buffer);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateBuffer failed: " + std::to_string(result)}.WithContext("vkCreateBuffer");
    }

    VkMemoryRequirements requirements{};
    api.GetBufferMemoryRequirements(device, buffer, &requirements);

    std::vector<VkMemoryType> types(memoryProperties.memoryTypes, memoryProperties.memoryTypes + memoryProperties.memoryTypeCount);
    auto memoryType = SelectMemoryType(requirements.memoryTypeBits, types, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
    if (!memoryType) {
        api.DestroyBuffer(device, buffer);
        return memoryType.ErrorValue();
    }

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = requirements.size;
    allocInfo.memoryTypeIndex = memoryType.Value();

    VkDeviceMemory memory = VK_NULL_HANDLE;
    result = api.AllocateMemory(device, &allocInfo, &memory);
    if (result != VK_SUCCESS) {
        api.DestroyBuffer(device, buffer);
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkAllocateMemory failed: " + std::to_string(result)}.WithContext("vkAllocateMemory");
    }

    result = api.BindBufferMemory(device, buffer, memory, 0);
    if (result != VK_SUCCESS) {
        api.FreeMemory(device, memory);
        api.DestroyBuffer(device, buffer);
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkBindBufferMemory failed: " + std::to_string(result)}.WithContext("vkBindBufferMemory");
    }

    const bool coherent = (memoryProperties.memoryTypes[memoryType.Value()].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0;

    return std::unique_ptr<VulkanBuffer>(new VulkanBuffer(api, device, buffer, memory, desc, coherent, nonCoherentAtomSize));
}

VulkanBuffer::VulkanBuffer(IVulkanBufferApi& api, VkDevice device, VkBuffer buffer, VkDeviceMemory memory, sparrow::rhi::BufferDesc desc, bool coherent, std::uint64_t atomSize)
    : api_(api), device_(device), buffer_(buffer), memory_(memory), desc_(desc), coherent_(coherent), atomSize_(atomSize) {}

VulkanBuffer::~VulkanBuffer() {
    if (buffer_ != VK_NULL_HANDLE) {
        api_.DestroyBuffer(device_, buffer_);
        buffer_ = VK_NULL_HANDLE;
    }
    if (memory_ != VK_NULL_HANDLE) {
        api_.FreeMemory(device_, memory_);
        memory_ = VK_NULL_HANDLE;
    }
}

sparrow::Result<void> VulkanBuffer::Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) {
    if (offset > desc_.size || size > desc_.size - offset) {
        return sparrow::Error{sparrow::ErrorCode::OutOfRange, "upload out of range"}.WithContext("VulkanBuffer::Upload");
    }

    void* mapped = nullptr;
    VkResult result = api_.MapMemory(device_, memory_, offset, size, 0, &mapped);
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
        range.memory = memory_;
        range.offset = alignedOffset;
        range.size = alignedEnd - alignedOffset;
        api_.FlushMappedMemoryRanges(device_, 1, &range);
    }

    api_.UnmapMemory(device_, memory_);
    return {};
}

}  // namespace sparrow::vulkan
