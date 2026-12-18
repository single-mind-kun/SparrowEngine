#pragma once

#include "VulkanBufferApi.h"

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

class VulkanTexture final : public rhi::ITexture {
public:
    const rhi::TextureDesc& Description() const override;
    VkImage Handle() const;

private:
    friend class VulkanTextureContext;
    explicit VulkanTexture(std::shared_ptr<VulkanTextureStorage> storage);
    std::shared_ptr<VulkanTextureStorage> storage_;
};

class VulkanTextureView final : public rhi::ITextureView {
public:
    ~VulkanTextureView() override;
    const rhi::TextureViewDesc& Description() const override { return desc_; }
    const rhi::TextureDesc& TextureDescription() const override;
    VkImageView Handle() const { return view_; }
    bool BelongsTo(const VulkanTextureContext* owner) const;

private:
    friend class VulkanTextureContext;
    VulkanTextureView(std::shared_ptr<VulkanTextureStorage> texture, const rhi::TextureViewDesc& desc);
    void DestroyNative();

    std::shared_ptr<VulkanTextureStorage> texture_;
    rhi::TextureViewDesc desc_;
    VkImageView view_ = VK_NULL_HANDLE;
};

class VulkanTextureContext {
public:
    VulkanTextureContext(IVulkanTextureApi& api, IVulkanBufferApi& memoryApi, VkDevice device,
        VkPhysicalDevice physicalDevice, const VkPhysicalDeviceMemoryProperties& memoryProperties);

    Result<std::unique_ptr<rhi::ITexture>> CreateTexture(const std::shared_ptr<VulkanTextureContext>& owner,
        const rhi::TextureDesc& desc);
    Result<std::unique_ptr<rhi::ITextureView>> CreateView(const rhi::ITexture& texture, const rhi::TextureViewDesc& desc);

    // The device has drained submitted work before closing its texture objects.
    void Close();

private:
    friend struct VulkanTextureStorage;
    friend class VulkanTextureView;

    IVulkanTextureApi& api_;
    IVulkanBufferApi& memoryApi_;
    VkDevice device_;
    VkPhysicalDevice physicalDevice_;
    VkPhysicalDeviceMemoryProperties memoryProperties_;
    std::mutex mutex_;
    std::unordered_set<VulkanTextureStorage*> textures_;
    std::unordered_set<VulkanTextureView*> views_;
};

}  // namespace sparrow::vulkan
