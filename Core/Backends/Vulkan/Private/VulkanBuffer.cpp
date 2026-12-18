#include "VulkanBuffer.h"

#include <cstring>
#include <string>
#include <utility>

namespace sparrow::vulkan {

struct VulkanBufferAllocation {
    explicit VulkanBufferAllocation(std::shared_ptr<VulkanBufferContext> owner) : owner(std::move(owner)) {}

    ~VulkanBufferAllocation() {
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->allocations_.erase(this);
        DestroyNative();
    }

    void DestroyNative() {
        if (native.resource != VK_NULL_HANDLE) {
            state.alive.store(false);
            owner->allocator_.DestroyBuffer(std::exchange(native, {}));
        }
    }

    std::shared_ptr<VulkanBufferContext> owner;
    VulkanResourceAllocation<VkBuffer> native;
    rhi::detail::ResourceStateSlot state;
};

void VulkanBufferContext::Close() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto* allocation : allocations_) {
        allocation->DestroyNative();
    }
    allocations_.clear();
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
    const sparrow::rhi::BufferDesc& desc,
    std::shared_ptr<VulkanBufferContext> owner) {
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = desc.size;
    info.usage = ToVkUsage(desc.usage);
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    auto allocation = std::make_shared<VulkanBufferAllocation>(owner);
    auto created = owner->allocator_.CreateBuffer(info, desc.access);
    if (!created) {
        return created.ErrorValue();
    }
    allocation->native = created.Value();
    {
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->allocations_.insert(allocation.get());
    }
    return std::unique_ptr<VulkanBuffer>(new VulkanBuffer(std::move(allocation), desc));
}

VulkanBuffer::VulkanBuffer(std::shared_ptr<VulkanBufferAllocation> allocation, rhi::BufferDesc desc)
    : allocation_(std::move(allocation)), desc_(desc) {}

VkBuffer VulkanBuffer::Handle() const { return allocation_->native.resource; }

std::shared_ptr<rhi::detail::ResourceStateSlot> VulkanBuffer::TrackingState() const {
    return {allocation_, &allocation_->state};
}

std::unique_ptr<VulkanBuffer> VulkanBuffer::RetainResource() const {
    return std::unique_ptr<VulkanBuffer>(new VulkanBuffer(allocation_, desc_));
}

bool VulkanBuffer::BelongsTo(const VulkanBufferContext* owner) const {
    return Handle() != VK_NULL_HANDLE && allocation_->owner.get() == owner;
}

sparrow::Result<void> VulkanBuffer::Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) {
    const auto& allocation = *allocation_;
    std::lock_guard<std::mutex> lock(allocation.owner->mutex_);
    if (Handle() == VK_NULL_HANDLE) {
        return Error{ErrorCode::InvalidHandle, "buffer belongs to a closed device"}.WithContext("VulkanBuffer::Upload");
    }
    if (desc_.access == rhi::MemoryAccess::GpuOnly) {
        return Error{ErrorCode::Unsupported, "GPU-only buffers cannot be uploaded directly"}.WithContext("VulkanBuffer::Upload");
    }
    if (offset > desc_.size || size > desc_.size - offset) {
        return sparrow::Error{sparrow::ErrorCode::OutOfRange, "upload out of range"}.WithContext("VulkanBuffer::Upload");
    }

    if (size == 0) {
        return {};
    }
    auto& allocator = allocation.owner->allocator_;
    void* mapped = nullptr;
    const auto result = allocator.Map(allocation.native.memory, &mapped);
    if (result != VK_SUCCESS) {
        return Error{ErrorCode::BackendFailure, "buffer memory map failed: " + std::to_string(result)}
            .WithContext("VulkanBuffer::Upload");
    }
    std::memcpy(static_cast<std::byte*>(mapped) + offset, data, size);
    const auto flush = allocator.Flush(allocation.native.memory, offset, size);
    allocator.Unmap(allocation.native.memory);
    if (flush != VK_SUCCESS) {
        return Error{ErrorCode::BackendFailure, "buffer memory flush failed: " + std::to_string(flush)}
            .WithContext("VulkanBuffer::Upload");
    }
    return {};
}

}  // namespace sparrow::vulkan
