#include <Sparrow/RHI/RenderingCommands.h>

#include <algorithm>
#include <cmath>

namespace sparrow::rhi {
namespace {

Result<void> ValidateAttachment(const ITextureView* view, Extent2D extent, TextureAspect aspect,
    AttachmentLoadOp load, AttachmentStoreOp store) {
    if (view == nullptr) {
        return Error{ErrorCode::InvalidHandle, "attachment has no texture view"}.WithContext("BeginRendering");
    }
    const auto& texture = view->TextureDescription();
    const auto& range = view->Description();
    const auto usage = aspect == TextureAspect::Depth ? TextureUsage::DepthAttachment : TextureUsage::ColorAttachment;
    if (range.aspect != aspect || (texture.usage & usage) == TextureUsage::None ||
        range.mipCount != 1 || range.layerCount != 1 || texture.dimension == TextureDimension::Texture3D ||
        range.firstMip >= texture.mipLevels || range.firstMip >= 32) {
        return Error{ErrorCode::InvalidArgument, "incompatible attachment view"}.WithContext("BeginRendering");
    }
    if (extent.width > std::max(1u, texture.extent.width >> range.firstMip) ||
        extent.height > std::max(1u, texture.extent.height >> range.firstMip)) {
        return Error{ErrorCode::InvalidArgument, "render area exceeds attachment mip extent"}.WithContext("BeginRendering");
    }
    if ((load != AttachmentLoadOp::Load && load != AttachmentLoadOp::Clear && load != AttachmentLoadOp::Discard) ||
        (store != AttachmentStoreOp::Store && store != AttachmentStoreOp::Discard)) {
        return Error{ErrorCode::InvalidArgument, "invalid attachment load or store operation"}.WithContext("BeginRendering");
    }
    return {};
}

}  // namespace

Result<AttachmentFormats> ValidateRenderingDesc(const RenderingDesc& desc) {
    if (desc.colors.empty() || desc.extent.width == 0 || desc.extent.height == 0) {
        return Error{ErrorCode::InvalidArgument, "rendering requires a non-empty area and at least one color attachment"}
            .WithContext("BeginRendering");
    }

    AttachmentFormats formats;
    formats.colors.reserve(desc.colors.size());
    for (const auto& color : desc.colors) {
        if (auto result = ValidateAttachment(color.view, desc.extent, TextureAspect::Color, color.load, color.store); !result) {
            return result.ErrorValue();
        }
        formats.colors.push_back(color.view->TextureDescription().format);
    }
    if (desc.depth) {
        const auto& depth = *desc.depth;
        if (auto result = ValidateAttachment(depth.view, desc.extent, TextureAspect::Depth, depth.load, depth.store); !result) {
            return result.ErrorValue();
        }
        if (depth.load == AttachmentLoadOp::Clear &&
            (!std::isfinite(depth.clear) || depth.clear < 0.0f || depth.clear > 1.0f)) {
            return Error{ErrorCode::InvalidArgument, "depth clear value must be between 0 and 1"}.WithContext("BeginRendering");
        }
        formats.depth = depth.view->TextureDescription().format;
    }
    return formats;
}

}  // namespace sparrow::rhi
