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

struct VulkanSamplerStorage {
    VulkanSamplerStorage(std::shared_ptr<VulkanSamplerContext> owner, const rhi::SamplerDesc& desc)
        : owner(std::move(owner)), desc(desc) {}

    ~VulkanSamplerStorage() {
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->liveSamplers_.erase(this);
        DestroyNative();
    }

    void DestroyNative() {
        if (sampler != VK_NULL_HANDLE) {
            owner->api_.DestroySampler(owner->device_, std::exchange(sampler, VK_NULL_HANDLE));
        }
    }

    std::shared_ptr<VulkanSamplerContext> owner;
    rhi::SamplerDesc desc;
    VkSampler sampler = VK_NULL_HANDLE;
};

VulkanSampler::VulkanSampler(std::shared_ptr<VulkanSamplerStorage> storage) : storage_(std::move(storage)) {}

const rhi::SamplerDesc& VulkanSampler::Description() const { return storage_->desc; }
VkSampler VulkanSampler::Handle() const { return storage_->sampler; }
bool VulkanSampler::BelongsTo(const VulkanSamplerContext* owner) const {
    return Handle() != VK_NULL_HANDLE && storage_->owner.get() == owner;
}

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

    auto storage = std::make_shared<VulkanSamplerStorage>(owner, desc);
    VkSampler native = VK_NULL_HANDLE;
    const auto result = owner->api_.CreateSampler(owner->device_, &info, &native);
    if (result != VK_SUCCESS) {
        return Error{ErrorCode::BackendFailure, "vkCreateSampler failed: " + std::to_string(result)}
            .WithContext("vkCreateSampler");
    }
    storage->sampler = native;
    {
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->liveSamplers_.insert(storage.get());
    }
    return std::unique_ptr<rhi::ISampler>(new VulkanSampler(std::move(storage)));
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
