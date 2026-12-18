#include <Sparrow/RHI/Sampler.h>

#include <cmath>

namespace sparrow::rhi {
namespace {

bool IsValid(SamplerFilter filter) {
    return filter == SamplerFilter::Nearest || filter == SamplerFilter::Linear;
}

bool IsValid(SamplerAddressMode mode) {
    return mode == SamplerAddressMode::Repeat || mode == SamplerAddressMode::MirrorRepeat ||
        mode == SamplerAddressMode::ClampToEdge;
}

}  // namespace

Result<void> ValidateSamplerDesc(const SamplerDesc& desc, bool anisotropyEnabled, float anisotropyLimit) {
    if (!IsValid(desc.minFilter) || !IsValid(desc.magFilter) || !IsValid(desc.mipFilter) ||
        !IsValid(desc.addressU) || !IsValid(desc.addressV) || !IsValid(desc.addressW)) {
        return Error{ErrorCode::InvalidArgument, "invalid sampler filter or address mode"}.WithContext("ValidateSamplerDesc");
    }
    if (!std::isfinite(desc.minLod) || !std::isfinite(desc.maxLod) || desc.minLod > desc.maxLod) {
        return Error{ErrorCode::InvalidArgument, "sampler LOD range must be finite and ordered"}.WithContext("ValidateSamplerDesc");
    }
    if (!std::isfinite(desc.maxAnisotropy) || desc.maxAnisotropy < 1.0f) {
        return Error{ErrorCode::InvalidArgument, "sampler anisotropy must be finite and at least 1"}
            .WithContext("ValidateSamplerDesc");
    }
    if (desc.maxAnisotropy > 1.0f) {
        if (!anisotropyEnabled) {
            return Error{ErrorCode::Unsupported, "sampler anisotropy is disabled"}.WithContext("ValidateSamplerDesc");
        }
        if (desc.maxAnisotropy > anisotropyLimit) {
            return Error{ErrorCode::InvalidArgument, "sampler anisotropy exceeds the device limit"}
                .WithContext("ValidateSamplerDesc");
        }
    }
    return {};
}

}  // namespace sparrow::rhi
