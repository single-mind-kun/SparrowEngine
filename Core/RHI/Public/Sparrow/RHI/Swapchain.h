#pragma once

#include <Sparrow/RHI/Types.h>

#include <cstdint>
#include <memory>
#include <optional>

namespace sparrow::rhi {

class ISemaphore;
enum class ResourceState;

class ISwapchainImage {
public:
    virtual ~ISwapchainImage() = default;
    virtual ResourceState CurrentState() const = 0;
};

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

// 后端无关的 Swapchain 接口。
class ISwapchain {
public:
    ISwapchain(const ISwapchain&) = delete;
    ISwapchain& operator=(const ISwapchain&) = delete;

    virtual ~ISwapchain() = default;

    virtual AcquireResult Acquire(const ISemaphore* signalSemaphore) = 0;
    virtual std::uint32_t ImageCount() const = 0;
    virtual void* ColorView(std::uint32_t index) const = 0;
    virtual void* ColorImage(std::uint32_t index) const = 0;
    // The reference carries identity and state. The swapchain owns the image's native lifetime.
    virtual std::shared_ptr<const ISwapchainImage> ImageResource(std::uint32_t index) const = 0;
    virtual Extent2D Extent() const = 0;
    virtual const SwapchainDesc& Description() const = 0;

protected:
    ISwapchain() = default;
};

}  // namespace sparrow::rhi
