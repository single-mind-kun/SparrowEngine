#include <Sparrow/RHI/BindingLayout.h>

#include <algorithm>

namespace sparrow::rhi {
namespace {

bool ValidVisibility(ShaderVisibility visibility) {
    constexpr auto valid = ShaderVisibility::Vertex | ShaderVisibility::Fragment;
    return visibility != ShaderVisibility::None && (visibility & valid) == visibility;
}

bool ValidSlot(const BindingSlotDesc& slot) {
    if (slot.count == 0 || !ValidVisibility(slot.visibility)) {
        return false;
    }
    switch (slot.kind) {
        case BindingKind::ConstantBuffer:
        case BindingKind::StorageBuffer:
            return true;
        case BindingKind::SampledTexture:
        case BindingKind::StorageTexture:
        case BindingKind::Sampler:
            return !slot.dynamicOffset;
    }
    return false;
}

}  // namespace

Result<BindingLayoutDesc> NormalizeBindingLayout(const BindingLayoutDesc& desc) {
    auto normalized = desc;
    std::sort(normalized.slots.begin(), normalized.slots.end(),
        [](const auto& left, const auto& right) { return left.binding < right.binding; });
    for (std::size_t i = 0; i < normalized.slots.size(); ++i) {
        const auto& slot = normalized.slots[i];
        if (!ValidSlot(slot) || (i != 0 && normalized.slots[i - 1].binding == slot.binding)) {
            return Error{ErrorCode::InvalidArgument, "invalid or duplicate binding slot"}
                .WithContext("CreateBindingLayout");
        }
    }
    return normalized;
}

Result<void> ValidatePushConstantRanges(const std::vector<PushConstantRange>& ranges, std::uint32_t limit) {
    auto usedVisibility = ShaderVisibility::None;
    for (const auto& range : ranges) {
        if (!ValidVisibility(range.visibility) || (usedVisibility & range.visibility) != ShaderVisibility::None ||
            range.offset % 4 != 0 || range.size == 0 || range.size % 4 != 0 ||
            range.offset >= limit || range.size > limit - range.offset) {
            return Error{ErrorCode::InvalidPipelineDescription, "invalid push constant range or stage overlap"}
                .WithContext("CreateGraphicsPipeline");
        }
        usedVisibility = usedVisibility | range.visibility;
    }
    return {};
}

}  // namespace sparrow::rhi
