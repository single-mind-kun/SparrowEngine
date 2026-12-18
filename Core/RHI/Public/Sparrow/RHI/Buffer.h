#pragma once

#include <Sparrow/Foundation/Result.h>

#include <cstddef>
#include <cstdint>

namespace sparrow::rhi {

// Buffer usage bitmask。
enum class BufferUsage : std::uint32_t {
    None = 0,
    Vertex = 1u << 0,
    CopySrc = 1u << 1,
    CopyDst = 1u << 2,
    Constant = 1u << 3,
    Storage = 1u << 4,
};

inline BufferUsage operator|(BufferUsage a, BufferUsage b) {
    return static_cast<BufferUsage>(static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
}

inline BufferUsage operator&(BufferUsage a, BufferUsage b) {
    return static_cast<BufferUsage>(static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
}

// CPU 可写与 GPU 专用内存访问模式。
enum class MemoryAccess {
    CpuToGpu,
    GpuOnly,
};

struct BufferDesc {
    std::uint64_t size = 0;
    BufferUsage usage = BufferUsage::None;
    MemoryAccess access = MemoryAccess::CpuToGpu;
};

// 拥有型 Buffer：不可复制，公开 size/usage，不暴露后端原生对象。
class IBuffer {
public:
    IBuffer(const IBuffer&) = delete;
    IBuffer& operator=(const IBuffer&) = delete;

    virtual ~IBuffer() = default;

    virtual std::uint64_t Size() const = 0;
    virtual BufferUsage Usage() const = 0;
    virtual sparrow::Result<void> Upload(std::uint64_t offset, const std::byte* data, std::uint64_t size) = 0;

protected:
    IBuffer() = default;
};

// 公共层 Buffer 描述符校验。
inline sparrow::Result<void> ValidateBufferDesc(const BufferDesc& desc) {
    if (desc.size == 0) {
        return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "buffer size must be non-zero"}.WithContext("ValidateBufferDesc");
    }
    const auto supported = BufferUsage::Vertex | BufferUsage::CopySrc | BufferUsage::CopyDst |
        BufferUsage::Constant | BufferUsage::Storage;
    if (desc.usage == BufferUsage::None || (desc.usage & supported) != desc.usage) {
        return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "invalid buffer usage"}.WithContext("ValidateBufferDesc");
    }
    if (desc.access != MemoryAccess::CpuToGpu && desc.access != MemoryAccess::GpuOnly) {
        return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "unsupported memory access"}.WithContext("ValidateBufferDesc");
    }
    return {};
}

}  // namespace sparrow::rhi
