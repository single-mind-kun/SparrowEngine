#include "SwapchainSelector.h"

#include <algorithm>

namespace sparrow::vulkan {
namespace {

bool Contains(const std::vector<sparrow::rhi::ColorFormat>& formats, sparrow::rhi::ColorFormat format) {
    return std::find(formats.begin(), formats.end(), format) != formats.end();
}

bool Contains(const std::vector<sparrow::rhi::PresentMode>& modes, sparrow::rhi::PresentMode mode) {
    return std::find(modes.begin(), modes.end(), mode) != modes.end();
}

std::uint32_t Clamp(std::uint32_t value, std::uint32_t low, std::uint32_t high) {
    return std::max(low, std::min(value, high));
}

bool IsFixed(const sparrow::rhi::Extent2D& extent) {
    return extent.width != 0xFFFFFFFFu && extent.height != 0xFFFFFFFFu;
}

}  // namespace

sparrow::rhi::SwapchainDesc SelectSwapchain(const SurfaceCapabilities& capabilities,
                                            const std::vector<sparrow::rhi::ColorFormat>& formats,
                                            const std::vector<sparrow::rhi::PresentMode>& modes,
                                            const sparrow::rhi::Extent2D& framebufferExtent) {
    sparrow::rhi::SwapchainDesc desc;

    if (Contains(formats, sparrow::rhi::ColorFormat::Bgra8Srgb)) {
        desc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    } else if (Contains(formats, sparrow::rhi::ColorFormat::Bgra8Unorm)) {
        desc.format = sparrow::rhi::ColorFormat::Bgra8Unorm;
    } else if (!formats.empty()) {
        desc.format = formats.front();
    }

    if (Contains(modes, sparrow::rhi::PresentMode::Mailbox)) {
        desc.presentMode = sparrow::rhi::PresentMode::Mailbox;
    } else if (Contains(modes, sparrow::rhi::PresentMode::Fifo)) {
        desc.presentMode = sparrow::rhi::PresentMode::Fifo;
    } else if (!modes.empty()) {
        desc.presentMode = modes.front();
    }

    if (IsFixed(capabilities.currentExtent)) {
        desc.extent = capabilities.currentExtent;
    } else {
        desc.extent.width = Clamp(framebufferExtent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        desc.extent.height = Clamp(framebufferExtent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    }

    std::uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount != 0) {
        imageCount = std::min(imageCount, capabilities.maxImageCount);
    }
    desc.imageCount = imageCount;

    return desc;
}

SharingConfig SelectSharing(std::uint32_t graphicsFamily, std::uint32_t presentFamily) {
    SharingConfig config;
    if (graphicsFamily == presentFamily) {
        config.mode = VK_SHARING_MODE_EXCLUSIVE;
        return config;
    }
    config.mode = VK_SHARING_MODE_CONCURRENT;
    config.indices = {graphicsFamily, presentFamily};
    std::sort(config.indices.begin(), config.indices.end());
    return config;
}

}  // namespace sparrow::vulkan
