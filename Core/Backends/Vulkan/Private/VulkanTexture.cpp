#include "VulkanTexture.h"

#include <string>
#include <utility>

namespace sparrow::vulkan {
namespace {

class RealVulkanTextureApi final : public IVulkanTextureApi {
public:
    VkResult GetImageFormatProperties(VkPhysicalDevice physicalDevice, VkFormat format, VkImageType type,
        VkImageUsageFlags usage, VkImageCreateFlags flags, VkImageFormatProperties* out) override {
        return vkGetPhysicalDeviceImageFormatProperties(physicalDevice, format, type, VK_IMAGE_TILING_OPTIMAL, usage, flags, out);
    }

    VkResult CreateImage(VkDevice device, const VkImageCreateInfo* info, VkImage* out) override {
        return vkCreateImage(device, info, nullptr, out);
    }

    void GetImageMemoryRequirements(VkDevice device, VkImage image, VkMemoryRequirements* out) override {
        vkGetImageMemoryRequirements(device, image, out);
    }

    VkResult BindImageMemory(VkDevice device, VkImage image, VkDeviceMemory memory) override {
        return vkBindImageMemory(device, image, memory, 0);
    }

    void DestroyImage(VkDevice device, VkImage image) override { vkDestroyImage(device, image, nullptr); }

    VkResult CreateImageView(VkDevice device, const VkImageViewCreateInfo* info, VkImageView* out) override {
        return vkCreateImageView(device, info, nullptr, out);
    }

    void DestroyImageView(VkDevice device, VkImageView view) override { vkDestroyImageView(device, view, nullptr); }
};

}  // namespace

VkFormat ToVkTextureFormat(rhi::TextureFormat format) {
    switch (format) {
        case rhi::TextureFormat::Bgra8Srgb: return VK_FORMAT_B8G8R8A8_SRGB;
        case rhi::TextureFormat::Bgra8Unorm: return VK_FORMAT_B8G8R8A8_UNORM;
        case rhi::TextureFormat::Rgba8Srgb: return VK_FORMAT_R8G8B8A8_SRGB;
        case rhi::TextureFormat::Rgba8Unorm: return VK_FORMAT_R8G8B8A8_UNORM;
        case rhi::TextureFormat::D32Float: return VK_FORMAT_D32_SFLOAT;
        case rhi::TextureFormat::Unknown: return VK_FORMAT_UNDEFINED;
    }
    return VK_FORMAT_UNDEFINED;
}

namespace {

VkImageUsageFlags ToVkUsage(rhi::TextureUsage usage) {
    constexpr std::pair<rhi::TextureUsage, VkImageUsageFlagBits> usages[] = {
        {rhi::TextureUsage::Sampled, VK_IMAGE_USAGE_SAMPLED_BIT},
        {rhi::TextureUsage::Storage, VK_IMAGE_USAGE_STORAGE_BIT},
        {rhi::TextureUsage::ColorAttachment, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT},
        {rhi::TextureUsage::DepthAttachment, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT},
        {rhi::TextureUsage::CopySrc, VK_IMAGE_USAGE_TRANSFER_SRC_BIT},
        {rhi::TextureUsage::CopyDst, VK_IMAGE_USAGE_TRANSFER_DST_BIT},
    };
    VkImageUsageFlags flags = 0;
    for (const auto& [rhiUsage, nativeUsage] : usages) {
        if ((usage & rhiUsage) != rhi::TextureUsage::None) {
            flags |= nativeUsage;
        }
    }
    return flags;
}

VkImageViewType ToVkViewType(rhi::TextureDimension dimension, std::uint32_t layers) {
    switch (dimension) {
        case rhi::TextureDimension::Texture3D: return VK_IMAGE_VIEW_TYPE_3D;
        case rhi::TextureDimension::Texture2DArray: return VK_IMAGE_VIEW_TYPE_2D_ARRAY;
        case rhi::TextureDimension::Cube:
            if (layers == 6) {
                return VK_IMAGE_VIEW_TYPE_CUBE;
            }
            return layers == 1 ? VK_IMAGE_VIEW_TYPE_2D : VK_IMAGE_VIEW_TYPE_2D_ARRAY;
        case rhi::TextureDimension::Texture2D: return VK_IMAGE_VIEW_TYPE_2D;
    }
    return VK_IMAGE_VIEW_TYPE_2D;
}

Error NativeError(const char* operation, VkResult result) {
    return Error{ErrorCode::BackendFailure, std::string(operation) + " failed: " + std::to_string(result)}
        .WithContext(operation);
}

}  // namespace

IVulkanTextureApi& DefaultVulkanTextureApi() {
    static RealVulkanTextureApi api;
    return api;
}

struct VulkanTextureStorage {
    VulkanTextureStorage(std::shared_ptr<VulkanTextureContext> owner, const rhi::TextureDesc& desc)
        : owner(std::move(owner)), desc(desc), states(static_cast<std::size_t>(desc.mipLevels) * desc.arrayLayers) {}

    ~VulkanTextureStorage() {
        std::lock_guard<std::mutex> lock(owner->mutex_);
        owner->textures_.erase(this);
        DestroyNative();
    }

    void DestroyNative() {
        if (native.resource != VK_NULL_HANDLE) {
            for (auto& state : states) {
                state.alive.store(false);
            }
            owner->allocator_.DestroyImage(std::exchange(native, {}));
        }
    }

    std::shared_ptr<VulkanTextureContext> owner;
    rhi::TextureDesc desc;
    VulkanResourceAllocation<VkImage> native;
    std::vector<rhi::detail::ResourceStateSlot> states;
};

VulkanTexture::VulkanTexture(std::shared_ptr<VulkanTextureStorage> storage) : storage_(std::move(storage)) {}

const rhi::TextureDesc& VulkanTexture::Description() const { return storage_->desc; }
VkImage VulkanTexture::Handle() const { return storage_->native.resource; }
bool VulkanTexture::BelongsTo(const VulkanTextureContext* owner) const {
    return Handle() != VK_NULL_HANDLE && storage_->owner.get() == owner;
}

std::shared_ptr<rhi::detail::ResourceStateSlot> VulkanTexture::TrackingState(std::uint32_t mip, std::uint32_t layer) const {
    return {storage_, &storage_->states[static_cast<std::size_t>(layer) * storage_->desc.mipLevels + mip]};
}

std::unique_ptr<VulkanTexture> VulkanTexture::RetainResource() const {
    return std::unique_ptr<VulkanTexture>(new VulkanTexture(storage_));
}

struct VulkanTextureViewStorage {
    VulkanTextureViewStorage(std::shared_ptr<VulkanTextureStorage> texture, const rhi::TextureViewDesc& desc)
        : texture(std::move(texture)), desc(desc) {}

    ~VulkanTextureViewStorage() {
        std::lock_guard<std::mutex> lock(texture->owner->mutex_);
        texture->owner->views_.erase(this);
        DestroyNative();
    }

    void DestroyNative() {
        if (view != VK_NULL_HANDLE) {
            texture->owner->api_.DestroyImageView(texture->owner->device_, std::exchange(view, VK_NULL_HANDLE));
        }
    }

    std::shared_ptr<VulkanTextureStorage> texture;
    rhi::TextureViewDesc desc;
    VkImageView view = VK_NULL_HANDLE;
};

VulkanTextureView::VulkanTextureView(std::shared_ptr<VulkanTextureViewStorage> storage)
    : storage_(std::move(storage)) {}

const rhi::TextureViewDesc& VulkanTextureView::Description() const { return storage_->desc; }
const rhi::TextureDesc& VulkanTextureView::TextureDescription() const { return storage_->texture->desc; }
VkImageView VulkanTextureView::Handle() const { return storage_->view; }
bool VulkanTextureView::BelongsTo(const VulkanTextureContext* owner) const {
    return Handle() != VK_NULL_HANDLE && storage_->texture->owner.get() == owner;
}

VulkanTextureContext::VulkanTextureContext(IVulkanTextureApi& api, IVulkanAllocator& allocator, VkDevice device,
    VkPhysicalDevice physicalDevice)
    : api_(api), allocator_(allocator), device_(device), physicalDevice_(physicalDevice) {}

Result<std::unique_ptr<rhi::ITexture>> VulkanTextureContext::CreateTexture(
    const std::shared_ptr<VulkanTextureContext>& owner, const rhi::TextureDesc& desc) {
    if (auto validation = rhi::ValidateTextureDesc(desc); !validation) {
        return validation.ErrorValue();
    }

    VkImageCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.flags = desc.dimension == rhi::TextureDimension::Cube ? VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT : 0;
    info.imageType = desc.dimension == rhi::TextureDimension::Texture3D ? VK_IMAGE_TYPE_3D : VK_IMAGE_TYPE_2D;
    info.format = ToVkTextureFormat(desc.format);
    info.extent = {desc.extent.width, desc.extent.height, desc.extent.depth};
    info.mipLevels = desc.mipLevels;
    info.arrayLayers = desc.arrayLayers;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = ToVkUsage(desc.usage);
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkImageFormatProperties properties{};
    const auto query = api_.GetImageFormatProperties(physicalDevice_, info.format, info.imageType, info.usage, info.flags, &properties);
    if (query != VK_SUCCESS && query != VK_ERROR_FORMAT_NOT_SUPPORTED) {
        return NativeError("vkGetPhysicalDeviceImageFormatProperties", query);
    }
    if (query == VK_ERROR_FORMAT_NOT_SUPPORTED || desc.mipLevels > properties.maxMipLevels ||
        desc.arrayLayers > properties.maxArrayLayers || (properties.sampleCounts & info.samples) == 0 ||
        info.extent.width > properties.maxExtent.width || info.extent.height > properties.maxExtent.height ||
        info.extent.depth > properties.maxExtent.depth) {
        return Error{ErrorCode::Unsupported, "device cannot create the requested texture"}
            .WithContext("vkGetPhysicalDeviceImageFormatProperties");
    }

    auto storage = std::make_shared<VulkanTextureStorage>(owner, desc);
    auto allocation = allocator_.CreateImage(info);
    if (!allocation) {
        return allocation.ErrorValue();
    }
    storage->native = allocation.Value();
    {
        std::lock_guard<std::mutex> lock(mutex_);
        textures_.insert(storage.get());
    }
    return std::unique_ptr<rhi::ITexture>(new VulkanTexture(std::move(storage)));
}

Result<std::unique_ptr<rhi::ITextureView>> VulkanTextureContext::CreateView(
    const rhi::ITexture& texture, const rhi::TextureViewDesc& desc) {
    const auto* vulkanTexture = dynamic_cast<const VulkanTexture*>(&texture);
    if (vulkanTexture == nullptr || vulkanTexture->storage_->owner.get() != this) {
        return Error{ErrorCode::InvalidHandle, "texture is from another device"}.WithContext("CreateTextureView");
    }
    const auto& textureDesc = texture.Description();
    if (auto validation = rhi::ValidateTextureViewDesc(textureDesc, desc); !validation) {
        return validation.ErrorValue();
    }

    VkImageViewCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    info.image = vulkanTexture->Handle();
    info.viewType = ToVkViewType(textureDesc.dimension, desc.layerCount);
    info.format = ToVkTextureFormat(textureDesc.format);
    info.subresourceRange.aspectMask = desc.aspect == rhi::TextureAspect::Depth
        ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT;
    info.subresourceRange.baseMipLevel = desc.firstMip;
    info.subresourceRange.levelCount = desc.mipCount;
    info.subresourceRange.baseArrayLayer = desc.firstLayer;
    info.subresourceRange.layerCount = desc.layerCount;

    auto storage = std::make_shared<VulkanTextureViewStorage>(vulkanTexture->storage_, desc);
    VkImageView native = VK_NULL_HANDLE;
    const auto result = api_.CreateImageView(device_, &info, &native);
    if (result != VK_SUCCESS) {
        return NativeError("vkCreateImageView", result);
    }
    storage->view = native;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        views_.insert(storage.get());
    }
    return std::unique_ptr<rhi::ITextureView>(new VulkanTextureView(std::move(storage)));
}

void VulkanTextureContext::Close() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto* view : views_) {
        view->DestroyNative();
    }
    for (auto* texture : textures_) {
        texture->DestroyNative();
    }
    views_.clear();
    textures_.clear();
    device_ = VK_NULL_HANDLE;
}

}  // namespace sparrow::vulkan
