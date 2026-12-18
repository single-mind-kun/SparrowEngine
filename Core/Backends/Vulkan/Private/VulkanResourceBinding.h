#pragma once

#include "VulkanBindingLayout.h"
#include "VulkanSampler.h"

#include <Sparrow/RHI/ResourceBinding.h>

#include <array>
#include <list>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace sparrow::vulkan {

class IVulkanDescriptorApi {
public:
    virtual ~IVulkanDescriptorApi() = default;
    virtual VkResult CreatePool(VkDevice device, const VkDescriptorPoolCreateInfo* info, VkDescriptorPool* out) = 0;
    virtual void DestroyPool(VkDevice device, VkDescriptorPool pool) = 0;
    virtual VkResult AllocateSet(VkDevice device, const VkDescriptorSetAllocateInfo* info, VkDescriptorSet* out) = 0;
    virtual VkResult FreeSet(VkDevice device, VkDescriptorPool pool, VkDescriptorSet set) = 0;
    virtual void UpdateSets(VkDevice device, std::uint32_t count, const VkWriteDescriptorSet* writes) = 0;
};

IVulkanDescriptorApi& DefaultVulkanDescriptorApi();

struct VulkanBindingSetStorage;

class VulkanDescriptorContext {
public:
    VulkanDescriptorContext(IVulkanDescriptorApi& api, VkDevice device) : api_(api), device_(device) {}
    void Close();

private:
    friend class VulkanResourceBindingSet;
    friend struct VulkanBindingSetStorage;

    using Counts = std::array<std::uint32_t, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT + 1>;
    struct Pool {
        VkDescriptorPool native = VK_NULL_HANDLE;
        Counts available{};
        std::uint32_t availableSets = 0;
        bool blocked = false;
    };

    Result<void> Allocate(VulkanBindingSetStorage& set);
    Result<void> Grow(const Counts& counts);
    VkResult TryAllocate(Pool& pool, VulkanBindingSetStorage& set);
    void Free(VulkanBindingSetStorage& set);

    IVulkanDescriptorApi& api_;
    VkDevice device_;
    std::mutex mutex_;
    std::list<Pool> pools_;
};

struct VulkanBindingSetStorage {
    ~VulkanBindingSetStorage();

    std::shared_ptr<VulkanDescriptorContext> owner;
    std::shared_ptr<const VulkanBindingLayoutStorage> layout;
    std::vector<std::shared_ptr<const void>> resources;
    std::vector<rhi::DynamicBufferBinding> dynamicBindings;
    VulkanDescriptorContext::Counts counts{};
    VulkanDescriptorContext::Pool* pool = nullptr;
    VkDescriptorSet native = VK_NULL_HANDLE;
};

class VulkanResourceBindingSet final : public rhi::IResourceBindingSet {
public:
    static Result<std::unique_ptr<rhi::IResourceBindingSet>> Create(
        const std::shared_ptr<VulkanDescriptorContext>& owner,
        const VulkanBindingLayoutContext* layouts,
        const VulkanSamplerContext* samplers,
        rhi::BufferViewLimits constantLimits,
        rhi::BufferViewLimits storageLimits,
        const rhi::ResourceBindingSetDesc& desc);

    const rhi::BindingLayoutDesc& Layout() const override { return storage_->layout->desc; }
    const std::shared_ptr<const VulkanBindingSetStorage>& Storage() const { return storage_; }

private:
    explicit VulkanResourceBindingSet(std::shared_ptr<const VulkanBindingSetStorage> storage)
        : storage_(std::move(storage)) {}
    std::shared_ptr<const VulkanBindingSetStorage> storage_;
};

}  // namespace sparrow::vulkan
