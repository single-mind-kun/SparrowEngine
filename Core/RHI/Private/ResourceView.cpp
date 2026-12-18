#include <Sparrow/RHI/ResourceView.h>

namespace sparrow::rhi {

Result<void> ValidateTextureResourceView(const ITextureView& view, ResourceViewType type) {
    const auto& texture = view.TextureDescription();
    TextureUsage requiredUsage = TextureUsage::None;
    switch (type) {
        case ResourceViewType::SampledTexture:
            requiredUsage = TextureUsage::Sampled;
            break;
        case ResourceViewType::StorageTexture:
            if (texture.format != TextureFormat::Rgba8Unorm && texture.format != TextureFormat::Bgra8Unorm) {
                return Error{ErrorCode::Unsupported, "format cannot be used with a storage texture view"}
                    .WithContext("CreateResourceView");
            }
            if (view.Description().mipCount != 1) {
                return Error{ErrorCode::InvalidArgument, "storage texture views require exactly one mip"}
                    .WithContext("CreateResourceView");
            }
            requiredUsage = TextureUsage::Storage;
            break;
        default:
            return Error{ErrorCode::InvalidArgument, "resource view type does not apply to textures"}
                .WithContext("CreateResourceView");
    }
    if ((texture.usage & requiredUsage) == TextureUsage::None) {
        return Error{ErrorCode::InvalidArgument, "texture is missing the required usage"}.WithContext("CreateResourceView");
    }
    return {};
}

Result<void> ValidateBufferResourceView(const IBuffer& buffer, const BufferViewDesc& desc, BufferViewLimits limits) {
    if (desc.type != ResourceViewType::ConstantBuffer && desc.type != ResourceViewType::StorageBuffer) {
        return Error{ErrorCode::InvalidArgument, "resource view type does not apply to buffers"}
            .WithContext("CreateResourceView");
    }
    const auto requiredUsage = desc.type == ResourceViewType::ConstantBuffer ? BufferUsage::Constant : BufferUsage::Storage;
    if ((buffer.Usage() & requiredUsage) == BufferUsage::None || desc.size == 0) {
        return Error{ErrorCode::InvalidArgument, "buffer view requires matching usage and a non-zero size"}
            .WithContext("CreateResourceView");
    }
    const auto bufferSize = buffer.Size();
    if (desc.offset > bufferSize || desc.size > bufferSize - desc.offset || desc.size > limits.maxRange) {
        return Error{ErrorCode::OutOfRange, "buffer view exceeds the buffer or device range"}.WithContext("CreateResourceView");
    }
    if (limits.alignment > 1 && desc.offset % limits.alignment != 0) {
        return Error{ErrorCode::InvalidArgument, "buffer view offset does not meet the device alignment"}
            .WithContext("CreateResourceView");
    }
    return {};
}

}  // namespace sparrow::rhi
