#include "VulkanBindingLayout.h"

#include <string>
#include <utility>
#include <vector>

namespace sparrow::vulkan {

VkShaderStageFlags ToVkVisibility(rhi::ShaderVisibility visibility) {
    VkShaderStageFlags stages = 0;
    if ((visibility & rhi::ShaderVisibility::Vertex) != rhi::ShaderVisibility::None) {
        stages |= VK_SHADER_STAGE_VERTEX_BIT;
    }
    if ((visibility & rhi::ShaderVisibility::Fragment) != rhi::ShaderVisibility::None) {
        stages |= VK_SHADER_STAGE_FRAGMENT_BIT;
    }
    return stages;
}

VkDescriptorType ToVkDescriptorType(const rhi::BindingSlotDesc& slot) {
    switch (slot.kind) {
        case rhi::BindingKind::SampledTexture: return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
        case rhi::BindingKind::StorageTexture: return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        case rhi::BindingKind::Sampler: return VK_DESCRIPTOR_TYPE_SAMPLER;
        case rhi::BindingKind::ConstantBuffer:
            return slot.dynamicOffset ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        case rhi::BindingKind::StorageBuffer:
            return slot.dynamicOffset ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    }
    return VK_DESCRIPTOR_TYPE_MAX_ENUM;
}

VulkanBindingLayoutStorage::VulkanBindingLayoutStorage(std::shared_ptr<VulkanBindingLayoutContext> owner,
    rhi::BindingLayoutDesc desc) : owner(std::move(owner)), desc(std::move(desc)) {}

VulkanBindingLayoutStorage::~VulkanBindingLayoutStorage() {
    std::lock_guard<std::mutex> lock(owner->mutex_);
    owner->layouts_.erase(this);
    DestroyNative();
}

void VulkanBindingLayoutStorage::DestroyNative() {
    if (layout != VK_NULL_HANDLE) {
        owner->api_.DestroyDescriptorSetLayout(owner->device_, std::exchange(layout, VK_NULL_HANDLE));
    }
}

void VulkanBindingLayoutContext::Close() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto* layout : layouts_) {
        layout->DestroyNative();
    }
    layouts_.clear();
}

Result<std::unique_ptr<rhi::IBindingLayout>> VulkanBindingLayout::Create(
    const std::shared_ptr<VulkanBindingLayoutContext>& owner, const rhi::BindingLayoutDesc& desc) {
    auto normalized = rhi::NormalizeBindingLayout(desc);
    if (!normalized) {
        return normalized.ErrorValue();
    }

    std::vector<VkDescriptorSetLayoutBinding> bindings;
    bindings.reserve(desc.slots.size());
    for (const auto& slot : normalized.Value().slots) {
        bindings.push_back({slot.binding, ToVkDescriptorType(slot), slot.count, ToVkVisibility(slot.visibility), nullptr});
    }
    VkDescriptorSetLayoutCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    info.bindingCount = static_cast<std::uint32_t>(bindings.size());
    info.pBindings = bindings.data();
    if (!owner->api_.SupportsDescriptorSetLayout(owner->device_, &info)) {
        return Error{ErrorCode::Unsupported, "device does not support the descriptor set layout"}.WithContext("CreateBindingLayout");
    }
    auto storage = std::make_shared<VulkanBindingLayoutStorage>(owner, std::move(normalized).Value());
    VkDescriptorSetLayout native = VK_NULL_HANDLE;
    const auto result = owner->api_.CreateDescriptorSetLayout(owner->device_, &info, &native);
    if (result != VK_SUCCESS) {
        return Error{ErrorCode::BackendFailure, "vkCreateDescriptorSetLayout failed: " + std::to_string(result)}
            .WithContext("vkCreateDescriptorSetLayout");
    }
    storage->layout = native;
    {
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->layouts_.insert(storage.get());
    }
    return std::unique_ptr<rhi::IBindingLayout>(new VulkanBindingLayout(std::move(storage)));
}

bool VulkanBindingLayout::BelongsTo(const VulkanBindingLayoutContext* owner) const {
    return storage_->layout != VK_NULL_HANDLE && storage_->owner.get() == owner;
}

}  // namespace sparrow::vulkan
