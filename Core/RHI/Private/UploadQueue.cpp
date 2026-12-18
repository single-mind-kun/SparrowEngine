#include <Sparrow/RHI/UploadQueue.h>

#include <algorithm>
#include <atomic>
#include <limits>

namespace sparrow::rhi {

IUploadQueue::IUploadQueue() {
    static std::atomic<std::uint64_t> nextId{1};
    id_ = nextId.fetch_add(1, std::memory_order_relaxed);
}

Result<void> ValidateBufferUpload(const IBuffer& target, std::uint64_t offset, const std::byte* data, std::size_t size) {
    if ((target.Usage() & BufferUsage::CopyDst) == BufferUsage::None || data == nullptr || size == 0 ||
        offset % 4 != 0 || size % 4 != 0) {
        return Error{ErrorCode::InvalidArgument, "buffer upload requires CopyDst, source data and a 4-byte aligned range"}
            .WithContext("EnqueueBuffer");
    }
    if (offset > target.Size() || size > target.Size() - offset) {
        return Error{ErrorCode::OutOfRange, "buffer upload exceeds destination size"}.WithContext("EnqueueBuffer");
    }
    return {};
}

Result<TextureUploadLayout> ValidateTextureUpload(const TextureDesc& target, const TextureUploadRegion& region,
    const std::byte* data, std::size_t size) {
    constexpr auto finalUsages = TextureUsage::Sampled | TextureUsage::Storage | TextureUsage::CopySrc |
        TextureUsage::ColorAttachment | TextureUsage::DepthAttachment;
    const auto usage = static_cast<std::uint32_t>(region.finalUsage);
    if ((target.usage & TextureUsage::CopyDst) == TextureUsage::None ||
        (finalUsages & region.finalUsage) != region.finalUsage || (target.usage & region.finalUsage) != region.finalUsage ||
        usage == 0 || (usage & (usage - 1)) != 0 || data == nullptr) {
        return Error{ErrorCode::InvalidArgument, "texture upload requires CopyDst, source data and one supported final usage"}
            .WithContext("EnqueueTexture");
    }
    if (region.mipLevel >= target.mipLevels || region.mipLevel >= 32 || region.arrayLayer >= target.arrayLayers) {
        return Error{ErrorCode::OutOfRange, "texture upload subresource is outside the destination"}.WithContext("EnqueueTexture");
    }
    const auto fits = [mip = region.mipLevel](std::uint32_t size, std::uint32_t start, std::uint32_t count) {
        const auto mipSize = std::max(1u, size >> mip);
        return start <= mipSize && count <= mipSize - start;
    };
    if (region.extent.width == 0 || region.extent.height == 0 || region.extent.depth == 0) {
        return Error{ErrorCode::InvalidArgument, "texture upload extent must be non-zero"}.WithContext("EnqueueTexture");
    }
    if (!fits(target.extent.width, region.x, region.extent.width) ||
        !fits(target.extent.height, region.y, region.extent.height) || !fits(target.extent.depth, region.z, region.extent.depth)) {
        return Error{ErrorCode::OutOfRange, "texture upload region exceeds destination bounds"}.WithContext("EnqueueTexture");
    }
    constexpr auto maxOffset = static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max());
    if (region.x > maxOffset || region.y > maxOffset || region.z > maxOffset) {
        return Error{ErrorCode::OutOfRange, "texture upload origin cannot be represented"}.WithContext("EnqueueTexture");
    }
    if (target.format == TextureFormat::Unknown) {
        return Error{ErrorCode::Unsupported, "texture format has no supported upload layout"}.WithContext("EnqueueTexture");
    }
    const auto rowBytes = std::uint64_t{region.extent.width} * 4;
    const auto rowCount = std::uint64_t{region.extent.height} * region.extent.depth;
    if (region.rowPitch < rowBytes || size < rowBytes || rowCount - 1 > (size - rowBytes) / region.rowPitch) {
        return Error{ErrorCode::InvalidArgument, "texture row pitch or source length is too small"}.WithContext("EnqueueTexture");
    }
    return TextureUploadLayout{static_cast<std::size_t>(rowBytes), static_cast<std::size_t>(rowCount)};
}

}  // namespace sparrow::rhi
