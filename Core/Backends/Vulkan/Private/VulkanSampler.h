#pragma once

#include <Sparrow/RHI/Sampler.h>

#include <vulkan/vulkan.h>

#include <memory>
#include <mutex>
#include <unordered_set>

namespace sparrow::vulkan {

class IVulkanSamplerApi {
public:
    virtual ~IVulkanSamplerApi() = default;
    virtual VkResult CreateSampler(VkDevice device, const VkSamplerCreateInfo* info, VkSampler* out) = 0;
    virtual void DestroySampler(VkDevice device, VkSampler sampler) = 0;
};

IVulkanSamplerApi& DefaultVulkanSamplerApi();

class VulkanSampler;

class VulkanSamplerContext {
public:
    VulkanSamplerContext(IVulkanSamplerApi& api, VkDevice device, bool anisotropyEnabled, float anisotropyLimit)
        : api_(api), device_(device), anisotropyEnabled_(anisotropyEnabled), anisotropyLimit_(anisotropyLimit) {}

    void Close();

private:
    friend class VulkanSampler;
    IVulkanSamplerApi& api_;
    VkDevice device_;
    bool anisotropyEnabled_;
    float anisotropyLimit_;
    std::mutex mutex_;
    std::unordered_set<VulkanSampler*> liveSamplers_;
};

class VulkanSampler final : public rhi::ISampler {
public:
    static Result<std::unique_ptr<rhi::ISampler>> Create(const std::shared_ptr<VulkanSamplerContext>& owner,
        const rhi::SamplerDesc& desc);
    ~VulkanSampler() override;

    const rhi::SamplerDesc& Description() const override { return desc_; }

private:
    friend class VulkanSamplerContext;
    VulkanSampler(std::shared_ptr<VulkanSamplerContext> owner, const rhi::SamplerDesc& desc);
    void DestroyNative();

    std::shared_ptr<VulkanSamplerContext> owner_;
    rhi::SamplerDesc desc_;
    VkSampler sampler_ = VK_NULL_HANDLE;
};

}  // namespace sparrow::vulkan
