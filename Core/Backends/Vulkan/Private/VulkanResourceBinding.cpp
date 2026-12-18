#include "VulkanResourceBinding.h"
#include "VulkanResourceView.h"

#include <algorithm>
#include <limits>
#include <string>

namespace sparrow::vulkan {
namespace {

class RealVulkanDescriptorApi final : public IVulkanDescriptorApi {
public:
    VkResult CreatePool(VkDevice device, const VkDescriptorPoolCreateInfo* info, VkDescriptorPool* out) override {
        return vkCreateDescriptorPool(device, info, nullptr, out);
    }
    void DestroyPool(VkDevice device, VkDescriptorPool pool) override { vkDestroyDescriptorPool(device, pool, nullptr); }
    VkResult AllocateSet(VkDevice device, const VkDescriptorSetAllocateInfo* info, VkDescriptorSet* out) override {
        return vkAllocateDescriptorSets(device, info, out);
    }
    VkResult FreeSet(VkDevice device, VkDescriptorPool pool, VkDescriptorSet set) override {
        return vkFreeDescriptorSets(device, pool, 1, &set);
    }
    void UpdateSets(VkDevice device, std::uint32_t count, const VkWriteDescriptorSet* writes) override {
        vkUpdateDescriptorSets(device, count, writes, 0, nullptr);
    }
};

bool PoolExhausted(VkResult result) {
    return result == VK_ERROR_OUT_OF_POOL_MEMORY || result == VK_ERROR_FRAGMENTED_POOL;
}

Error NativeError(const char* operation, VkResult result) {
    return Error{ErrorCode::BackendFailure, std::string(operation) + " failed: " + std::to_string(result)}
        .WithContext(operation);
}

}  // namespace

IVulkanDescriptorApi& DefaultVulkanDescriptorApi() {
    static RealVulkanDescriptorApi api;
    return api;
}

VulkanBindingSetStorage::~VulkanBindingSetStorage() {
    if (native != VK_NULL_HANDLE) {
        owner->Free(*this);
    }
}

Result<void> VulkanDescriptorContext::Grow(const Counts& counts) {
    std::uint32_t sets = 8;
    for (const auto count : counts) {
        if (count != 0) {
            sets = std::min(sets, std::numeric_limits<std::uint32_t>::max() / count);
        }
    }
    Pool block;
    block.availableSets = sets;
    std::vector<VkDescriptorPoolSize> sizes;
    for (std::size_t i = 0; i < counts.size(); ++i) {
        if (counts[i] != 0) {
            block.available[i] = counts[i] * sets;
            sizes.push_back({static_cast<VkDescriptorType>(i), block.available[i]});
        }
    }
    VkDescriptorPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    info.maxSets = sets;
    info.poolSizeCount = static_cast<std::uint32_t>(sizes.size());
    info.pPoolSizes = sizes.data();

    pools_.push_back(block);
    VkDescriptorPool native = VK_NULL_HANDLE;
    const auto result = api_.CreatePool(device_, &info, &native);
    if (result != VK_SUCCESS) {
        pools_.pop_back();
        return NativeError("vkCreateDescriptorPool", result);
    }
    pools_.back().native = native;
    return {};
}

VkResult VulkanDescriptorContext::TryAllocate(Pool& pool, VulkanBindingSetStorage& set) {
    VkDescriptorSetAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    info.descriptorPool = pool.native;
    info.descriptorSetCount = 1;
    info.pSetLayouts = &set.layout->layout;
    VkDescriptorSet native = VK_NULL_HANDLE;
    const auto result = api_.AllocateSet(device_, &info, &native);
    if (result == VK_SUCCESS) {
        set.native = native;
        set.pool = &pool;
        --pool.availableSets;
        for (std::size_t i = 0; i < set.counts.size(); ++i) {
            pool.available[i] -= set.counts[i];
        }
    }
    return result;
}

Result<void> VulkanDescriptorContext::Allocate(VulkanBindingSetStorage& set) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& pool : pools_) {
        if (pool.blocked || pool.availableSets == 0 || !std::equal(set.counts.begin(), set.counts.end(),
            pool.available.begin(), [](auto required, auto available) { return required <= available; })) {
            continue;
        }
        const auto result = TryAllocate(pool, set);
        if (result == VK_SUCCESS) {
            return {};
        }
        if (!PoolExhausted(result)) {
            return NativeError("vkAllocateDescriptorSets", result);
        }
        pool.blocked = true;
    }
    VkResult last = VK_ERROR_OUT_OF_POOL_MEMORY;
    for (int attempt = 0; attempt < 2; ++attempt) {
        if (auto result = Grow(set.counts); !result) {
            return result.ErrorValue();
        }
        last = TryAllocate(pools_.back(), set);
        if (last == VK_SUCCESS) {
            return {};
        }
        api_.DestroyPool(device_, pools_.back().native);
        pools_.pop_back();
        if (!PoolExhausted(last)) {
            break;
        }
    }
    return NativeError("vkAllocateDescriptorSets", last);
}

void VulkanDescriptorContext::Free(VulkanBindingSetStorage& set) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (device_ == VK_NULL_HANDLE) {
        return;
    }
    auto& pool = *set.pool;
    if (api_.FreeSet(device_, pool.native, set.native) != VK_SUCCESS) {
        pool.blocked = true;
        return;
    }
    ++pool.availableSets;
    for (std::size_t i = 0; i < set.counts.size(); ++i) {
        pool.available[i] += set.counts[i];
    }
    pool.blocked = false;
}

void VulkanDescriptorContext::Close() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& pool : pools_) {
        api_.DestroyPool(device_, pool.native);
    }
    pools_.clear();
    device_ = VK_NULL_HANDLE;
}

Result<std::unique_ptr<rhi::IResourceBindingSet>> VulkanResourceBindingSet::Create(
    const std::shared_ptr<VulkanDescriptorContext>& owner,
    const VulkanBindingLayoutContext* layouts,
    const VulkanSamplerContext* samplers,
    rhi::BufferViewLimits constantLimits,
    rhi::BufferViewLimits storageLimits,
    const rhi::ResourceBindingSetDesc& desc) {
    const auto* layout = dynamic_cast<const VulkanBindingLayout*>(desc.layout);
    if (layout == nullptr || !layout->BelongsTo(layouts)) {
        return Error{ErrorCode::InvalidHandle, "foreign binding layout"}.WithContext("CreateResourceBindingSet");
    }
    auto ordered = rhi::NormalizeResourceWrites(desc);
    if (!ordered) {
        return ordered.ErrorValue();
    }
    const auto& writes = ordered.Value();
    if (writes.size() > std::numeric_limits<std::uint32_t>::max()) {
        return Error{ErrorCode::OutOfRange, "too many resource writes"}.WithContext("CreateResourceBindingSet");
    }

    auto storage = std::make_shared<VulkanBindingSetStorage>();
    storage->owner = owner;
    storage->layout = layout->RetainStorage();
    storage->resources.reserve(writes.size());
    std::vector<VkWriteDescriptorSet> nativeWrites(writes.size());
    std::vector<VkDescriptorImageInfo> images(writes.size());
    std::vector<VkDescriptorBufferInfo> buffers(writes.size());
    for (std::size_t i = 0; i < writes.size(); ++i) {
        const auto& write = writes[i];
        const auto& slot = *rhi::FindBindingSlot(storage->layout->desc, write.binding);
        auto& native = nativeWrites[i];
        native.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        native.dstBinding = write.binding;
        native.dstArrayElement = write.arrayIndex;
        native.descriptorCount = 1;
        native.descriptorType = ToVkDescriptorType(slot);
        ++storage->counts[static_cast<std::size_t>(native.descriptorType)];

        if (write.sampler != nullptr) {
            const auto* sampler = dynamic_cast<const VulkanSampler*>(write.sampler);
            if (sampler == nullptr || !sampler->BelongsTo(samplers)) {
                return Error{ErrorCode::InvalidHandle, "foreign sampler"}.WithContext("CreateResourceBindingSet");
            }
            storage->resources.push_back(sampler->RetainStorage());
            images[i].sampler = sampler->Handle();
            native.pImageInfo = &images[i];
            continue;
        }
        const auto* resource = dynamic_cast<const VulkanResourceView*>(write.resource);
        if (resource == nullptr || !resource->BelongsTo(layouts)) {
            return Error{ErrorCode::InvalidHandle, "foreign resource view"}.WithContext("CreateResourceBindingSet");
        }
        storage->resources.push_back(resource->RetainStorage());
        if (const auto view = resource->BufferRange()) {
            buffers[i] = {resource->Buffer(), view->offset, view->size};
            native.pBufferInfo = &buffers[i];
            if (slot.dynamicOffset) {
                const auto limits = slot.kind == rhi::BindingKind::ConstantBuffer ? constantLimits : storageLimits;
                storage->dynamicBindings.push_back({*view, resource->BufferSize(), limits.alignment});
            }
        } else {
            images[i].imageView = resource->ImageView();
            images[i].imageLayout = slot.kind == rhi::BindingKind::StorageTexture
                ? VK_IMAGE_LAYOUT_GENERAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            native.pImageInfo = &images[i];
        }
    }

    if (auto allocated = owner->Allocate(*storage); !allocated) {
        return allocated.ErrorValue();
    }
    for (auto& write : nativeWrites) {
        write.dstSet = storage->native;
    }
    if (!nativeWrites.empty()) {
        owner->api_.UpdateSets(owner->device_, static_cast<std::uint32_t>(nativeWrites.size()), nativeWrites.data());
    }
    return std::unique_ptr<rhi::IResourceBindingSet>(new VulkanResourceBindingSet(std::move(storage)));
}

}  // namespace sparrow::vulkan
