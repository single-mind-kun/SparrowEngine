#pragma once

#include <Sparrow/RHI/Buffer.h>
#include <Sparrow/RHI/Texture.h>

#include <cstdint>
#include <optional>

namespace sparrow::rhi {

enum class ResourceViewType { SampledTexture, StorageTexture, ConstantBuffer, StorageBuffer };

struct BufferViewDesc {
    ResourceViewType type = ResourceViewType::ConstantBuffer;
    std::uint64_t offset = 0;
    std::uint64_t size = 0;
};

struct BufferViewLimits {
    std::uint64_t alignment;
    std::uint64_t maxRange;
};

class IResourceView {
public:
    IResourceView(const IResourceView&) = delete;
    IResourceView& operator=(const IResourceView&) = delete;
    virtual ~IResourceView() = default;

    virtual ResourceViewType Type() const = 0;
    virtual std::optional<BufferViewDesc> BufferRange() const = 0;

protected:
    IResourceView() = default;
};

Result<void> ValidateTextureResourceView(const ITextureView& view, ResourceViewType type);
Result<void> ValidateBufferResourceView(const IBuffer& buffer, const BufferViewDesc& desc, BufferViewLimits limits);

}  // namespace sparrow::rhi
