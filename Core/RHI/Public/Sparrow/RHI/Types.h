#pragma once

#include <cstdint>

namespace sparrow::rhi {

// 图形后端枚举，用于工厂选择实现；不暴露任何后端原生类型。
enum class GraphicsBackend {
    Fake,
    Vulkan,
    D3D12,
    Metal,
};

struct BackendCreateDesc {
    GraphicsBackend backend = GraphicsBackend::Fake;
    bool enableValidation = false;
};

// 后端无关的颜色格式。
enum class ColorFormat {
    Unknown,
    Bgra8Srgb,
    Bgra8Unorm,
    Rgba8Srgb,
    Rgba8Unorm,
};

// 后端无关的呈现模式。
enum class PresentMode {
    Immediate,
    Mailbox,
    Fifo,
    FifoRelaxed,
};

struct Extent2D {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

inline bool operator==(const Extent2D& a, const Extent2D& b) {
    return a.width == b.width && a.height == b.height;
}

inline bool operator!=(const Extent2D& a, const Extent2D& b) {
    return !(a == b);
}

}  // namespace sparrow::rhi
