#pragma once

#include <Sparrow/Foundation/Result.h>

#include <cstdint>

namespace sparrow::rhi {

enum class TextureDimension { Texture2D, Texture2DArray, Texture3D, Cube };
enum class TextureFormat { Unknown, Bgra8Srgb, Bgra8Unorm, Rgba8Srgb, Rgba8Unorm, D32Float };
enum class TextureAspect { Color, Depth };

enum class TextureUsage : std::uint32_t {
    None = 0,
    Sampled = 1u << 0,
    Storage = 1u << 1,
    ColorAttachment = 1u << 2,
    DepthAttachment = 1u << 3,
    CopySrc = 1u << 4,
    CopyDst = 1u << 5,
};

constexpr TextureUsage operator|(TextureUsage lhs, TextureUsage rhs) {
    return static_cast<TextureUsage>(static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

constexpr TextureUsage operator&(TextureUsage lhs, TextureUsage rhs) {
    return static_cast<TextureUsage>(static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

struct Extent3D {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    std::uint32_t depth = 1;
};

struct TextureDesc {
    TextureDimension dimension = TextureDimension::Texture2D;
    TextureFormat format = TextureFormat::Unknown;
    TextureUsage usage = TextureUsage::None;
    Extent3D extent{};
    std::uint32_t mipLevels = 1;
    std::uint32_t arrayLayers = 1;
};

struct TextureViewDesc {
    TextureAspect aspect = TextureAspect::Color;
    std::uint32_t firstMip = 0;
    std::uint32_t mipCount = 1;
    std::uint32_t firstLayer = 0;
    std::uint32_t layerCount = 1;
};

class ITexture {
public:
    ITexture(const ITexture&) = delete;
    ITexture& operator=(const ITexture&) = delete;
    virtual ~ITexture() = default;

    virtual const TextureDesc& Description() const = 0;

protected:
    ITexture() = default;
};

// The view keeps the texture storage alive within the lifetime of its device.
class ITextureView {
public:
    ITextureView(const ITextureView&) = delete;
    ITextureView& operator=(const ITextureView&) = delete;
    virtual ~ITextureView() = default;

    virtual const TextureViewDesc& Description() const = 0;
    virtual const TextureDesc& TextureDescription() const = 0;

protected:
    ITextureView() = default;
};

Result<void> ValidateTextureDesc(const TextureDesc& desc);
Result<void> ValidateTextureViewDesc(const TextureDesc& texture, const TextureViewDesc& desc);

}  // namespace sparrow::rhi
