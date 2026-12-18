#pragma once

#include "VulkanAllocator.h"
#include "VulkanTexture.h"

#include <algorithm>
#include <string>
#include <vector>

namespace sparrow::test {

class FakeVulkanAllocator final : public vulkan::IVulkanAllocator {
public:
    FakeVulkanAllocator(vulkan::IVulkanBufferApi& buffers, vulkan::IVulkanTextureApi& textures,
        VkPhysicalDevice physicalDevice, VkDevice device, std::vector<std::string>* events = nullptr)
        : buffers_(buffers), textures_(textures), device_(device), events_(events) {
        buffers_.GetPhysicalDeviceMemoryProperties(physicalDevice, &properties_);
        VkPhysicalDeviceProperties properties{};
        buffers_.GetPhysicalDeviceProperties(physicalDevice, &properties);
        atomSize_ = properties.limits.nonCoherentAtomSize;
    }

    ~FakeVulkanAllocator() override {
        Record("DestroyAllocator");
    }

    Result<vulkan::VulkanResourceAllocation<VkBuffer>> CreateBuffer(
        const VkBufferCreateInfo& info, rhi::MemoryAccess access) override {
        VkBuffer resource = VK_NULL_HANDLE;
        const auto create = buffers_.CreateBuffer(device_, &info, &resource);
        if (create != VK_SUCCESS) {
            return NativeError("vkCreateBuffer", create);
        }
        VkMemoryRequirements requirements{};
        buffers_.GetBufferMemoryRequirements(device_, resource, &requirements);
        const auto required = access == rhi::MemoryAccess::CpuToGpu
            ? VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        auto result = Allocate(requirements, required, "vkBindBufferMemory", [&](VkDeviceMemory memory) {
            return buffers_.BindBufferMemory(device_, resource, memory, 0);
        });
        if (!result) {
            buffers_.DestroyBuffer(device_, resource);
            return result.ErrorValue();
        }
        return vulkan::VulkanResourceAllocation<VkBuffer>{resource, std::move(result).Value().release()};
    }

    Result<vulkan::VulkanResourceAllocation<VkImage>> CreateImage(const VkImageCreateInfo& info) override {
        VkImage resource = VK_NULL_HANDLE;
        const auto create = textures_.CreateImage(device_, &info, &resource);
        if (create != VK_SUCCESS) {
            return NativeError("vkCreateImage", create);
        }
        VkMemoryRequirements requirements{};
        textures_.GetImageMemoryRequirements(device_, resource, &requirements);
        auto result = Allocate(requirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, "vkBindImageMemory", [&](VkDeviceMemory memory) {
            return textures_.BindImageMemory(device_, resource, memory);
        });
        if (!result) {
            textures_.DestroyImage(device_, resource);
            return result.ErrorValue();
        }
        return vulkan::VulkanResourceAllocation<VkImage>{resource, std::move(result).Value().release()};
    }

    void DestroyBuffer(vulkan::VulkanResourceAllocation<VkBuffer> allocation) override {
        buffers_.DestroyBuffer(device_, allocation.resource);
        Free(allocation.memory);
    }

    void DestroyImage(vulkan::VulkanResourceAllocation<VkImage> allocation) override {
        textures_.DestroyImage(device_, allocation.resource);
        Free(allocation.memory);
    }

    VkResult Map(void* allocation, void** data) override {
        const auto& memory = *static_cast<Memory*>(allocation);
        return buffers_.MapMemory(device_, memory.handle, 0, memory.size, 0, data);
    }

    VkResult Flush(void* allocation, VkDeviceSize offset, VkDeviceSize size) override {
        const auto& memory = *static_cast<Memory*>(allocation);
        if ((memory.flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0) {
            return VK_SUCCESS;
        }
        const auto start = offset - offset % atomSize_;
        const auto end = offset + size;
        const auto remainder = end % atomSize_;
        const auto alignedEnd = remainder == 0 ? end : end + std::min(atomSize_ - remainder, memory.size - end);
        VkMappedMemoryRange range{};
        range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range.memory = memory.handle;
        range.offset = start;
        range.size = alignedEnd - start;
        return buffers_.FlushMappedMemoryRanges(device_, 1, &range);
    }

    void Unmap(void* allocation) override {
        buffers_.UnmapMemory(device_, static_cast<Memory*>(allocation)->handle);
    }

    static Result<std::uint32_t> SelectMemoryType(std::uint32_t typeBits,
        const VkPhysicalDeviceMemoryProperties& properties, VkMemoryPropertyFlags required) {
        std::uint32_t first = properties.memoryTypeCount;
        for (std::uint32_t i = 0; i < properties.memoryTypeCount; ++i) {
            const auto flags = properties.memoryTypes[i].propertyFlags;
            if ((typeBits & (1u << i)) == 0 || (flags & required) != required) {
                continue;
            }
            if ((flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0) {
                return i;
            }
            first = std::min(first, i);
        }
        if (first != properties.memoryTypeCount) {
            return first;
        }
        return Error{ErrorCode::NoCompatibleMemoryType, "no compatible memory type"};
    }

private:
    struct Memory {
        VkDeviceMemory handle = VK_NULL_HANDLE;
        VkDeviceSize size = 0;
        VkMemoryPropertyFlags flags = 0;
    };

    template <typename Bind>
    Result<std::unique_ptr<Memory>> Allocate(const VkMemoryRequirements& requirements,
        VkMemoryPropertyFlags required, const char* bindOperation, Bind bind) {
        auto type = SelectMemoryType(requirements.memoryTypeBits, properties_, required);
        if (!type) {
            return type.ErrorValue();
        }

        VkMemoryAllocateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        info.allocationSize = requirements.size;
        info.memoryTypeIndex = type.Value();
        auto memory = std::make_unique<Memory>();
        memory->size = requirements.size;
        memory->flags = properties_.memoryTypes[type.Value()].propertyFlags;
        const auto result = buffers_.AllocateMemory(device_, &info, &memory->handle);
        if (result != VK_SUCCESS) {
            return NativeError("vkAllocateMemory", result);
        }
        const auto bound = bind(memory->handle);
        if (bound != VK_SUCCESS) {
            Free(memory.release());
            return NativeError(bindOperation, bound);
        }
        return memory;
    }

    void Free(void* allocation) {
        auto memory = std::unique_ptr<Memory>(static_cast<Memory*>(allocation));
        buffers_.FreeMemory(device_, memory->handle);
        Record("DestroyAllocation");
    }

    static Error NativeError(const char* operation, VkResult result) {
        return Error{ErrorCode::BackendFailure, std::string(operation) + " failed: " + std::to_string(result)}
            .WithContext(operation);
    }

    void Record(const char* event) {
        if (events_ != nullptr) {
            events_->emplace_back(event);
        }
    }

    vulkan::IVulkanBufferApi& buffers_;
    vulkan::IVulkanTextureApi& textures_;
    VkDevice device_;
    std::vector<std::string>* events_;
    VkPhysicalDeviceMemoryProperties properties_{};
    VkDeviceSize atomSize_ = 1;
};

}  // namespace sparrow::test
