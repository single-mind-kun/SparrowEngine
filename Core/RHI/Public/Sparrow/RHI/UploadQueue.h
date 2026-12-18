#pragma once

#include <Sparrow/RHI/Buffer.h>
#include <Sparrow/RHI/Texture.h>

#include <cstddef>
#include <cstdint>

namespace sparrow::rhi {

struct TextureUploadRegion {
    std::uint32_t mipLevel = 0;
    std::uint32_t arrayLayer = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t z = 0;
    Extent3D extent{};
    std::size_t rowPitch = 0;
    TextureUsage finalUsage = TextureUsage::Sampled;
};

struct UploadTicket {
    std::uint64_t value = 0;
    std::uint64_t queue = 0;
};

class IUploadQueue {
public:
    IUploadQueue(const IUploadQueue&) = delete;
    IUploadQueue& operator=(const IUploadQueue&) = delete;
    virtual ~IUploadQueue() = default;

    // FIFO writes own the source bytes as soon as enqueue succeeds. Buffer ranges are 4-byte aligned.
    virtual Result<void> EnqueueBuffer(const IBuffer& target, std::uint64_t offset, const std::byte* data, std::size_t size) = 0;
    // Uploads a region of one previously unused mip/layer. Each depth slice starts after extent.height rows.
    virtual Result<void> EnqueueTexture(const ITexture& target, const TextureUploadRegion& region,
        const std::byte* data, std::size_t size) = 0;
    // One batch may be in flight per queue. A failed submit preserves the pending requests for retry.
    virtual Result<UploadTicket> Submit() = 0;
    // Tickets belong to their issuing queue. Completed tickets remain queryable until the queue closes.
    virtual Result<bool> Poll(UploadTicket ticket) = 0;

protected:
    IUploadQueue();
    UploadTicket Ticket(std::uint64_t value) const { return {value, id_}; }
    bool Owns(UploadTicket value) const { return value.queue == id_ && value.value != 0; }

private:
    std::uint64_t id_;
};

struct TextureUploadLayout {
    std::size_t rowBytes;
    std::size_t rowCount;
};

Result<void> ValidateBufferUpload(const IBuffer& target, std::uint64_t offset, const std::byte* data, std::size_t size);
Result<TextureUploadLayout> ValidateTextureUpload(const TextureDesc& target, const TextureUploadRegion& region,
    const std::byte* data, std::size_t size);

}  // namespace sparrow::rhi
