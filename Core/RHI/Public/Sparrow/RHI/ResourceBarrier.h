#pragma once

#include <Sparrow/RHI/Buffer.h>
#include <Sparrow/RHI/Texture.h>

#include <memory>
#include <vector>

namespace sparrow::rhi {

class ISwapchainImage;

enum class ResourceState {
    Undefined,
    CopySrc,
    CopyDst,
    VertexRead,
    ConstantRead,
    ShaderRead,
    StorageReadWrite,
    ColorAttachment,
    DepthAttachment,
    Present,
};

struct BufferBarrier {
    const IBuffer* buffer = nullptr;
    ResourceState before = ResourceState::Undefined;
    ResourceState after = ResourceState::Undefined;
};

struct TextureBarrierRange {
    std::uint32_t firstMip = 0;
    std::uint32_t mipCount = 1;
    std::uint32_t firstLayer = 0;
    std::uint32_t layerCount = 1;
};

struct TextureBarrier {
    const ITexture* texture = nullptr;
    TextureBarrierRange range;
    ResourceState before = ResourceState::Undefined;
    ResourceState after = ResourceState::Undefined;
};

struct SwapchainImageBarrier {
    std::shared_ptr<const ISwapchainImage> image;
    ResourceState before = ResourceState::Undefined;
    ResourceState after = ResourceState::Undefined;
};

struct ResourceBarrierBatch {
    std::vector<BufferBarrier> buffers;
    std::vector<TextureBarrier> textures;
    std::vector<SwapchainImageBarrier> swapchainImages;
};

}  // namespace sparrow::rhi
