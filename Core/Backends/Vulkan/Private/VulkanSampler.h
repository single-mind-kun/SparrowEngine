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
struct VulkanSamplerStorage;

class VulkanSamplerContext {
public:
    VulkanSamplerContext(IVulkanSamplerApi& api, VkDevice device, bool anisotropyEnabled, float anisotropyLimit)
        : api_(api), device_(device), anisotropyEnabled_(anisotropyEnabled), anisotropyLimit_(anisotropyLimit) {}

    void Close();

private:
    friend class VulkanSampler;
    friend struct VulkanSamplerStorage;
    IVulkanSamplerApi& api_;
    VkDevice device_;
    bool anisotropyEnabled_;
    float anisotropyLimit_;
    std::mutex mutex_;
    std::unordered_set<VulkanSamplerStorage*> liveSamplers_;
};

class VulkanSampler final : public rhi::ISampler {
public:
    static Result<std::unique_ptr<rhi::ISampler>> Create(const std::shared_ptr<VulkanSamplerContext>& owner,
        const rhi::SamplerDesc& desc);
    const rhi::SamplerDesc& Description() const override;
    VkSampler Handle() const;
    bool BelongsTo(const VulkanSamplerContext* owner) const;
    std::shared_ptr<const VulkanSamplerStorage> RetainStorage() const { return storage_; }

private:
    explicit VulkanSampler(std::shared_ptr<VulkanSamplerStorage> storage);
    std::shared_ptr<VulkanSamplerStorage> storage_;
};

}  // namespace sparrow::vulkan
