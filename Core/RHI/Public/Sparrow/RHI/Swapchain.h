#pragma once

#include <Sparrow/RHI/Types.h>

#include <cstdint>
#include <optional>

namespace sparrow::rhi {

enum class AcquireStatus {
    Success,
    Suboptimal,
    OutOfDate,
    Error,
};

enum class PresentStatus {
    Success,
    Suboptimal,
    OutOfDate,
    Error,
};

struct AcquireResult {
    AcquireStatus status = AcquireStatus::Error;
    std::optional<std::uint32_t> imageIndex;
};

// Swapchain 最终配置，返回给 Renderer 用于 Pipeline 与呈现。
struct SwapchainDesc {
    ColorFormat format = ColorFormat::Unknown;
    PresentMode presentMode = PresentMode::Fifo;
    Extent2D extent{};
    std::uint32_t imageCount = 0;
};

}  // namespace sparrow::rhi
