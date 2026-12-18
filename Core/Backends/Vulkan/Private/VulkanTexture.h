#pragma once

#include "VulkanAllocator.h"
#include "../../../RHI/Private/ResourceStateTracking.h"

#include <Sparrow/RHI/Texture.h>

#include <memory>
#include <mutex>
#include <unordered_set>

namespace sparrow::vulkan {

class IVulkanTextureApi {
public:
    virtual ~IVulkanTextureApi() = default;
    virtual VkResult GetImageFormatProperties(VkPhysicalDevice physicalDevice, VkFormat format, VkImageType type,
        VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties* out) = 0;
    virtual VkResult CreateImage(VkDevice device, const VkImageCreateInfo* info, VkImage* out) = 0;
    virtual void GetImageMemoryRequirements(VkDevice device, VkImage image, VkMemoryRequirements* out) = 0;
    virtual VkResult BindImageMemory(VkDevice device, VkImage image, VkDeviceMemory memory) = 0;
    virtual void DestroyImage(VkDevice device, VkImage image) = 0;
    virtual VkResult CreateImageView(VkDevice device, const VkImageViewCreateInfo* info, VkImageView* out) = 0;
    virtual void DestroyImageView(VkDevice device, VkImageView view) = 0;
};

IVulkanTextureApi& DefaultVulkanTextureApi();
VkFormat ToVkTextureFormat(rhi::TextureFormat format);

class VulkanTextureContext;
struct VulkanTextureStorage;
struct VulkanTextureViewStorage;

class VulkanTexture final : public rhi::ITexture {
public:
    const rhi::TextureDesc& Description() const override;
    VkImage Handle() const;
    bool BelongsTo(const VulkanTextureContext* owner) const;
    std::shared_ptr<rhi::detail::ResourceStateSlot> TrackingState(std::uint32_t mip, std::uint32_t layer) const;
    std::unique_ptr<VulkanTexture> RetainResource() const;

private:
    friend class VulkanTextureContext;
    explicit VulkanTexture(std::shared_ptr<VulkanTextureStorage> storage);
    std::shared_ptr<VulkanTextureStorage> storage_;
};

class VulkanTextureView final : public rhi::ITextureView {
public:
    const rhi::TextureViewDesc& Description() const override;
    const rhi::TextureDesc& TextureDescription() const override;
    VkImageView Handle() const;
    bool BelongsTo(const VulkanTextureContext* owner) const;
    std::shared_ptr<const VulkanTextureViewStorage> RetainStorage() const { return storage_; }

private:
    friend class VulkanTextureContext;
    explicit VulkanTextureView(std::shared_ptr<VulkanTextureViewStorage> storage);

    std::shared_ptr<VulkanTextureViewStorage> storage_;
};

class VulkanTextureContext {
public:
    VulkanTextureContext(IVulkanTextureApi& api, IVulkanAllocator& allocator, VkDevice device, VkPhysicalDevice physicalDevice);

    Result<std::unique_ptr<rhi::ITexture>> CreateTexture(const std::shared_ptr<VulkanTextureContext>& owner,
        const rhi::TextureDesc& desc);
    Result<std::unique_ptr<rhi::ITextureView>> CreateView(const rhi::ITexture& texture, const rhi::TextureViewDesc& desc);

    // The device has drained submitted work before closing its texture objects.
    void Close();

private:
    friend struct VulkanTextureStorage;
    friend struct VulkanTextureViewStorage;

    IVulkanTextureApi& api_;
    IVulkanAllocator& allocator_;
    VkDevice device_;
    VkPhysicalDevice physicalDevice_;
    std::mutex mutex_;
    std::unordered_set<VulkanTextureStorage*> textures_;
    std::unordered_set<VulkanTextureViewStorage*> views_;
};

}  // namespace sparrow::vulkan
