#pragma once

#include <Sparrow/Foundation/Result.h>

#include <cstdint>
#include <vector>

namespace sparrow::rhi {

enum class BindingKind { SampledTexture, StorageTexture, Sampler, ConstantBuffer, StorageBuffer };

enum class ShaderVisibility : std::uint32_t { None = 0, Vertex = 1u << 0, Fragment = 1u << 1 };

constexpr ShaderVisibility operator|(ShaderVisibility lhs, ShaderVisibility rhs) {
    return static_cast<ShaderVisibility>(static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

constexpr ShaderVisibility operator&(ShaderVisibility lhs, ShaderVisibility rhs) {
    return static_cast<ShaderVisibility>(static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

struct BindingSlotDesc {
    std::uint32_t binding = 0;
    BindingKind kind = BindingKind::SampledTexture;
    std::uint32_t count = 1;
    ShaderVisibility visibility = ShaderVisibility::Fragment;
    bool dynamicOffset = false;

    bool operator==(const BindingSlotDesc& other) const {
        return binding == other.binding && kind == other.kind && count == other.count &&
            visibility == other.visibility && dynamicOffset == other.dynamicOffset;
    }
};

struct BindingLayoutDesc {
    std::vector<BindingSlotDesc> slots;
    bool operator==(const BindingLayoutDesc& other) const { return slots == other.slots; }
};

struct PushConstantRange {
    ShaderVisibility visibility = ShaderVisibility::None;
    std::uint32_t offset = 0;
    std::uint32_t size = 0;
};

class IBindingLayout {
public:
    IBindingLayout(const IBindingLayout&) = delete;
    IBindingLayout& operator=(const IBindingLayout&) = delete;
    virtual ~IBindingLayout() = default;

    // The slots are returned in ascending binding-number order.
    virtual const BindingLayoutDesc& Description() const = 0;

protected:
    IBindingLayout() = default;
};

Result<BindingLayoutDesc> NormalizeBindingLayout(const BindingLayoutDesc& desc);
Result<void> ValidatePushConstantRanges(const std::vector<PushConstantRange>& ranges, std::uint32_t limit);

}  // namespace sparrow::rhi
