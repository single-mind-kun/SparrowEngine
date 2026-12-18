#include "VulkanSampler.h"

#include <string>
#include <utility>

namespace sparrow::vulkan {
namespace {

class RealVulkanSamplerApi final : public IVulkanSamplerApi {
public:
    VkResult CreateSampler(VkDevice device, const VkSamplerCreateInfo* info, VkSampler* out) override {
        return vkCreateSampler(device, info, nullptr, out);
    }

    void DestroySampler(VkDevice device, VkSampler sampler) override { vkDestroySampler(device, sampler, nullptr); }
};

VkFilter ToVkFilter(rhi::SamplerFilter filter) {
    return filter == rhi::SamplerFilter::Linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
}

VkSamplerAddressMode ToVkAddress(rhi::SamplerAddressMode mode) {
    switch (mode) {
        case rhi::SamplerAddressMode::Repeat: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
        case rhi::SamplerAddressMode::MirrorRepeat: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
        case rhi::SamplerAddressMode::ClampToEdge: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    }
    return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
}

}  // namespace

IVulkanSamplerApi& DefaultVulkanSamplerApi() {
    static RealVulkanSamplerApi api;
    return api;
}

VulkanSampler::VulkanSampler(std::shared_ptr<VulkanSamplerContext> owner, const rhi::SamplerDesc& desc)
    : owner_(std::move(owner)), desc_(desc) {}

Result<std::unique_ptr<rhi::ISampler>> VulkanSampler::Create(const std::shared_ptr<VulkanSamplerContext>& owner,
    const rhi::SamplerDesc& desc) {
    if (auto validation = rhi::ValidateSamplerDesc(desc, owner->anisotropyEnabled_, owner->anisotropyLimit_); !validation) {
        return validation.ErrorValue();
    }

    VkSamplerCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    info.minFilter = ToVkFilter(desc.minFilter);
    info.magFilter = ToVkFilter(desc.magFilter);
    info.mipmapMode = desc.mipFilter == rhi::SamplerFilter::Linear
        ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
    info.addressModeU = ToVkAddress(desc.addressU);
    info.addressModeV = ToVkAddress(desc.addressV);
    info.addressModeW = ToVkAddress(desc.addressW);
    info.minLod = desc.minLod;
    info.maxLod = desc.maxLod;
    info.anisotropyEnable = desc.maxAnisotropy > 1.0f ? VK_TRUE : VK_FALSE;
    info.maxAnisotropy = desc.maxAnisotropy;

    auto sampler = std::unique_ptr<VulkanSampler>(new VulkanSampler(owner, desc));
    VkSampler native = VK_NULL_HANDLE;
    const auto result = owner->api_.CreateSampler(owner->device_, &info, &native);
    if (result != VK_SUCCESS) {
        return Error{ErrorCode::BackendFailure, "vkCreateSampler failed: " + std::to_string(result)}
            .WithContext("vkCreateSampler");
    }
    sampler->sampler_ = native;
    {
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->liveSamplers_.insert(sampler.get());
    }
    return std::unique_ptr<rhi::ISampler>(std::move(sampler));
}

VulkanSampler::~VulkanSampler() {
    std::lock_guard<std::mutex> lock(owner_->mutex_);
    owner_->liveSamplers_.erase(this);
    DestroyNative();
}

void VulkanSampler::DestroyNative() {
    if (sampler_ != VK_NULL_HANDLE) {
        owner_->api_.DestroySampler(owner_->device_, std::exchange(sampler_, VK_NULL_HANDLE));
    }
}

void VulkanSamplerContext::Close() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto* sampler : liveSamplers_) {
        sampler->DestroyNative();
    }
    liveSamplers_.clear();
    device_ = VK_NULL_HANDLE;
}

}  // namespace sparrow::vulkan
