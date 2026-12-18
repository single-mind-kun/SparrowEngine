#pragma once

#include <Sparrow/Foundation/Result.h>

namespace sparrow::rhi {

enum class SamplerFilter { Nearest, Linear };
enum class SamplerAddressMode { Repeat, MirrorRepeat, ClampToEdge };

struct SamplerDesc {
    SamplerFilter minFilter = SamplerFilter::Nearest;
    SamplerFilter magFilter = SamplerFilter::Nearest;
    SamplerFilter mipFilter = SamplerFilter::Nearest;
    SamplerAddressMode addressU = SamplerAddressMode::ClampToEdge;
    SamplerAddressMode addressV = SamplerAddressMode::ClampToEdge;
    SamplerAddressMode addressW = SamplerAddressMode::ClampToEdge;
    float minLod = 0.0f;
    float maxLod = 0.0f;
    float maxAnisotropy = 1.0f;
};

class ISampler {
public:
    ISampler(const ISampler&) = delete;
    ISampler& operator=(const ISampler&) = delete;
    virtual ~ISampler() = default;

    virtual const SamplerDesc& Description() const = 0;

protected:
    ISampler() = default;
};

Result<void> ValidateSamplerDesc(const SamplerDesc& desc, bool anisotropyEnabled, float anisotropyLimit);

}  // namespace sparrow::rhi
