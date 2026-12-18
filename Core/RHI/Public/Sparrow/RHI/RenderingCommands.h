#pragma once

#include <Sparrow/RHI/Texture.h>
#include <Sparrow/RHI/Types.h>

#include <array>
#include <optional>
#include <vector>

namespace sparrow::rhi {

// 动态渲染目标：MVP 单一 color target。
struct RenderingTarget {
    void* colorView = nullptr;  // 不透明；Vulkan 中为 VkImageView。
    float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    Extent2D extent{};
};

enum class AttachmentLoadOp { Load, Clear, Discard };
enum class AttachmentStoreOp { Store, Discard };

struct ColorAttachmentDesc {
    const ITextureView* view = nullptr;
    AttachmentLoadOp load = AttachmentLoadOp::Clear;
    AttachmentStoreOp store = AttachmentStoreOp::Store;
    std::array<float, 4> clear = {0.0f, 0.0f, 0.0f, 1.0f};
};

struct DepthAttachmentDesc {
    const ITextureView* view = nullptr;
    AttachmentLoadOp load = AttachmentLoadOp::Clear;
    AttachmentStoreOp store = AttachmentStoreOp::Store;
    float clear = 1.0f;
};

// The caller prepares attachment layouts and keeps the views alive until submission completes.
struct RenderingDesc {
    Extent2D extent{};
    std::vector<ColorAttachmentDesc> colors;
    std::optional<DepthAttachmentDesc> depth;
};

struct AttachmentFormats {
    std::vector<TextureFormat> colors;
    TextureFormat depth = TextureFormat::Unknown;

    bool operator!=(const AttachmentFormats& other) const {
        return colors != other.colors || depth != other.depth;
    }
};

constexpr bool IsColorTextureFormat(TextureFormat format) {
    return format == TextureFormat::Bgra8Srgb || format == TextureFormat::Bgra8Unorm ||
        format == TextureFormat::Rgba8Srgb || format == TextureFormat::Rgba8Unorm;
}

constexpr TextureFormat ToTextureFormat(ColorFormat format) {
    switch (format) {
        case ColorFormat::Bgra8Srgb: return TextureFormat::Bgra8Srgb;
        case ColorFormat::Bgra8Unorm: return TextureFormat::Bgra8Unorm;
        case ColorFormat::Rgba8Srgb: return TextureFormat::Rgba8Srgb;
        case ColorFormat::Rgba8Unorm: return TextureFormat::Rgba8Unorm;
        case ColorFormat::Unknown: return TextureFormat::Unknown;
    }
    return TextureFormat::Unknown;
}

Result<AttachmentFormats> ValidateRenderingDesc(const RenderingDesc& desc);

}  // namespace sparrow::rhi
