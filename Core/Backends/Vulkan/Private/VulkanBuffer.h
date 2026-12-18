#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Buffer.h>

#include "VulkanBufferApi.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_set>
#include <vector>

namespace sparrow::vulkan {

struct VulkanBufferAllocation;

class VulkanBufferContext {
public:
    void Close();

private:
    friend struct VulkanBufferAllocation;
    friend class VulkanBuffer;
    std::mutex mutex_;
    std::unordered_set<VulkanBufferAllocation*> allocations_;
};

// 选择满足 typeBits 与 required properties 的内存类型，优先 HostCoherent。
sparrow::Result<std::uint32_t> SelectMemoryType(std::uint32_t typeBits,
                                               const std::vector<VkMemoryType>& types,
                                               VkMemoryPropertyFlags required);

// 拥有型 Vulkan Buffer（VkBuffer + VkDeviceMemory）。
class VulkanBuffer : public sparrow::rhi::IBuffer {
public:
    VulkanBuffer(const VulkanBuffer&) = delete;
    VulkanBuffer& operator=(const VulkanBuffer&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanBuffer>> Create(
        IVulkanBufferApi& api,
        VkDevice device,
        const VkPhysicalDeviceMemoryProperties& memoryProperties,
        std::uint64_t nonCoherentAtomSize,
        const sparrow::rhi::BufferDesc& desc,
        std::shared_ptr<VulkanBufferContext> owner = {});

    ~VulkanBuffer() override = default;

    std::uint64_t Size() const override { return desc_.size; }
    sparrow::rhi::BufferUsage Usage() const override { return desc_.usage; }
    sparrow::Result<void> Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) override;

    VkBuffer Handle() const;
    bool BelongsTo(const VulkanBufferContext* owner) const;
    std::shared_ptr<const VulkanBufferAllocation> RetainAllocation() const { return allocation_; }

private:
    VulkanBuffer(std::shared_ptr<VulkanBufferAllocation> allocation, sparrow::rhi::BufferDesc desc, bool coherent, std::uint64_t atomSize);

    std::shared_ptr<VulkanBufferAllocation> allocation_;
    sparrow::rhi::BufferDesc desc_;
    bool coherent_ = false;
    std::uint64_t atomSize_ = 0;
};

}  // namespace sparrow::vulkan
