#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Buffer.h>

#include "VulkanAllocator.h"
#include "../../../RHI/Private/ResourceStateTracking.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_set>

namespace sparrow::vulkan {

struct VulkanBufferAllocation;

class VulkanBufferContext {
public:
    explicit VulkanBufferContext(IVulkanAllocator& allocator) : allocator_(allocator) {}
    void Close();

private:
    friend struct VulkanBufferAllocation;
    friend class VulkanBuffer;
    IVulkanAllocator& allocator_;
    std::mutex mutex_;
    std::unordered_set<VulkanBufferAllocation*> allocations_;
};

// 拥有型 Vulkan Buffer，与派生资源视图共享底层分配。
class VulkanBuffer : public sparrow::rhi::IBuffer {
public:
    VulkanBuffer(const VulkanBuffer&) = delete;
    VulkanBuffer& operator=(const VulkanBuffer&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanBuffer>> Create(
        const sparrow::rhi::BufferDesc& desc,
        std::shared_ptr<VulkanBufferContext> owner);

    ~VulkanBuffer() override = default;

    std::uint64_t Size() const override { return desc_.size; }
    sparrow::rhi::BufferUsage Usage() const override { return desc_.usage; }
    sparrow::Result<void> Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) override;

    VkBuffer Handle() const;
    bool BelongsTo(const VulkanBufferContext* owner) const;
    std::shared_ptr<const VulkanBufferAllocation> RetainAllocation() const { return allocation_; }
    std::shared_ptr<rhi::detail::ResourceStateSlot> TrackingState() const;
    std::unique_ptr<VulkanBuffer> RetainResource() const;

private:
    VulkanBuffer(std::shared_ptr<VulkanBufferAllocation> allocation, sparrow::rhi::BufferDesc desc);

    std::shared_ptr<VulkanBufferAllocation> allocation_;
    sparrow::rhi::BufferDesc desc_;
};

}  // namespace sparrow::vulkan
