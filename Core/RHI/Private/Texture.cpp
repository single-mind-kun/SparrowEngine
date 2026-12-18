#include <Sparrow/RHI/Texture.h>

#include <algorithm>

namespace sparrow::rhi {
namespace {

bool ValidDimension(const TextureDesc& desc) {
    switch (desc.dimension) {
        case TextureDimension::Texture2D:
            return desc.extent.depth == 1 && desc.arrayLayers == 1;
        case TextureDimension::Texture2DArray:
            return desc.extent.depth == 1 && desc.arrayLayers != 0;
        case TextureDimension::Texture3D:
            return desc.arrayLayers == 1;
        case TextureDimension::Cube:
            return desc.extent.depth == 1 && desc.extent.width == desc.extent.height && desc.arrayLayers == 6;
    }
    return false;
}

bool IsValidFormat(TextureFormat format) {
    switch (format) {
        case TextureFormat::Bgra8Srgb:
        case TextureFormat::Bgra8Unorm:
        case TextureFormat::Rgba8Srgb:
        case TextureFormat::Rgba8Unorm:
        case TextureFormat::D32Float:
            return true;
        case TextureFormat::Unknown:
            return false;
    }
    return false;
}

bool Fits(std::uint32_t first, std::uint32_t count, std::uint32_t limit) {
    return count != 0 && first < limit && count <= limit - first;
}

constexpr auto viewUsages = TextureUsage::Sampled | TextureUsage::Storage |
    TextureUsage::ColorAttachment | TextureUsage::DepthAttachment;

}  // namespace

Result<void> ValidateTextureDesc(const TextureDesc& desc) {
    if (desc.extent.width == 0 || desc.extent.height == 0 || desc.extent.depth == 0 || !ValidDimension(desc)) {
        return Error{ErrorCode::InvalidArgument, "inconsistent texture dimensions or layer count"}
            .WithContext("ValidateTextureDesc");
    }

    std::uint32_t maxMipLevels = 0;
    for (auto size = std::max({desc.extent.width, desc.extent.height, desc.extent.depth}); size; size >>= 1) {
        ++maxMipLevels;
    }
    if (desc.mipLevels == 0 || desc.mipLevels > maxMipLevels) {
        return Error{ErrorCode::InvalidArgument, "invalid texture mip level count"}.WithContext("ValidateTextureDesc");
    }

    constexpr auto knownUsages = viewUsages | TextureUsage::CopySrc | TextureUsage::CopyDst;
    if (!IsValidFormat(desc.format) || desc.usage == TextureUsage::None || (desc.usage & knownUsages) != desc.usage) {
        return Error{ErrorCode::InvalidArgument, "invalid texture format or usage"}.WithContext("ValidateTextureDesc");
    }
    const auto invalidAttachment = desc.format == TextureFormat::D32Float
        ? TextureUsage::ColorAttachment : TextureUsage::DepthAttachment;
    if ((desc.usage & invalidAttachment) != TextureUsage::None) {
        return Error{ErrorCode::InvalidArgument, "attachment usage conflicts with the texture aspect"}
            .WithContext("ValidateTextureDesc");
    }
    return {};
}

Result<void> ValidateTextureViewDesc(const TextureDesc& texture, const TextureViewDesc& desc) {
    const auto aspect = texture.format == TextureFormat::D32Float ? TextureAspect::Depth : TextureAspect::Color;
    if (desc.aspect != aspect || (texture.usage & viewUsages) == TextureUsage::None) {
        return Error{ErrorCode::InvalidArgument, "view aspect or texture usage does not support an image view"}
            .WithContext("ValidateTextureViewDesc");
    }
    if (!Fits(desc.firstMip, desc.mipCount, texture.mipLevels) ||
        !Fits(desc.firstLayer, desc.layerCount, texture.arrayLayers)) {
        return Error{ErrorCode::OutOfRange, "texture view subresource range exceeds the texture"}
            .WithContext("ValidateTextureViewDesc");
    }
    return {};
}

}  // namespace sparrow::rhi
