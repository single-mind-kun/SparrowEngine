#include <Sparrow/RHI/ResourceBinding.h>

#include <algorithm>
#include <tuple>

namespace sparrow::rhi {
namespace {

bool Matches(const ResourceBindingWrite& write, BindingKind kind) {
    if (kind == BindingKind::Sampler) {
        return write.sampler != nullptr && write.resource == nullptr;
    }
    if (write.resource == nullptr || write.sampler != nullptr) {
        return false;
    }
    switch (kind) {
        case BindingKind::SampledTexture: return write.resource->Type() == ResourceViewType::SampledTexture;
        case BindingKind::StorageTexture: return write.resource->Type() == ResourceViewType::StorageTexture;
        case BindingKind::ConstantBuffer: return write.resource->Type() == ResourceViewType::ConstantBuffer;
        case BindingKind::StorageBuffer: return write.resource->Type() == ResourceViewType::StorageBuffer;
        case BindingKind::Sampler: return false;
    }
    return false;
}

}  // namespace

const BindingSlotDesc* FindBindingSlot(const BindingLayoutDesc& layout, std::uint32_t binding) {
    const auto it = std::lower_bound(layout.slots.begin(), layout.slots.end(), binding,
        [](const auto& slot, auto number) { return slot.binding < number; });
    return it != layout.slots.end() && it->binding == binding ? &*it : nullptr;
}

Result<std::vector<ResourceBindingWrite>> NormalizeResourceWrites(const ResourceBindingSetDesc& desc) {
    if (desc.layout == nullptr) {
        return Error{ErrorCode::InvalidHandle, "resource set requires a binding layout"}.WithContext("CreateResourceBindingSet");
    }
    const auto& layout = desc.layout->Description();
    auto remaining = desc.writes.size();
    for (const auto& slot : layout.slots) {
        if (slot.count > remaining) {
            return Error{ErrorCode::InvalidArgument, "resource set is missing bindings"}.WithContext("CreateResourceBindingSet");
        }
        remaining -= slot.count;
    }
    if (remaining != 0) {
        return Error{ErrorCode::InvalidArgument, "resource set has extra bindings"}.WithContext("CreateResourceBindingSet");
    }
    auto writes = desc.writes;
    const auto key = [](const auto& write) { return std::tie(write.binding, write.arrayIndex); };
    std::sort(writes.begin(), writes.end(), [&](const auto& left, const auto& right) { return key(left) < key(right); });
    for (std::size_t i = 0; i < writes.size(); ++i) {
        const auto& write = writes[i];
        const auto* slot = FindBindingSlot(layout, write.binding);
        if (slot == nullptr || write.arrayIndex >= slot->count || !Matches(write, slot->kind) ||
            (i != 0 && key(write) == key(writes[i - 1]))) {
            return Error{ErrorCode::InvalidArgument, "resource set contains an invalid or duplicate write"}
                .WithContext("CreateResourceBindingSet");
        }
    }
    return writes;
}

Result<void> ValidateDynamicOffsets(const std::vector<DynamicBufferBinding>& bindings, const std::vector<std::uint32_t>& offsets) {
    if (bindings.size() != offsets.size()) {
        return Error{ErrorCode::InvalidArgument, "dynamic offset count differs from the layout"}.WithContext("BindResourceSet");
    }
    for (std::size_t i = 0; i < bindings.size(); ++i) {
        const auto& binding = bindings[i];
        const std::uint64_t offset = offsets[i];
        if (binding.alignment > 1 && offset % binding.alignment != 0) {
            return Error{ErrorCode::InvalidArgument, "dynamic offset does not meet the buffer alignment"}.WithContext("BindResourceSet");
        }
        if (binding.view.offset > binding.bufferSize ||
            binding.view.size > binding.bufferSize - binding.view.offset ||
            offset > binding.bufferSize - binding.view.offset - binding.view.size) {
            return Error{ErrorCode::OutOfRange, "dynamic offset exceeds the bound buffer"}.WithContext("BindResourceSet");
        }
    }
    return {};
}

}  // namespace sparrow::rhi
