#pragma once

#include <Sparrow/RHI/Swapchain.h>

#define NOMINMAX
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace sparrow::vulkan {

// 合成 Surface capabilities（纯数据，无 Vulkan 类型）。
struct SurfaceCapabilities {
    std::uint32_t minImageCount = 0;
    std::uint32_t maxImageCount = 0;
    sparrow::rhi::Extent2D currentExtent{0xFFFFFFFFu, 0xFFFFFFFFu};
    sparrow::rhi::Extent2D minImageExtent{};
    sparrow::rhi::Extent2D maxImageExtent{};
};

// 确定性地选择 format/presentMode/extent/imageCount。
sparrow::rhi::SwapchainDesc SelectSwapchain(const SurfaceCapabilities& capabilities,
                                            const std::vector<sparrow::rhi::ColorFormat>& formats,
                                            const std::vector<sparrow::rhi::PresentMode>& modes,
                                            const sparrow::rhi::Extent2D& framebufferExtent);

// Swapchain 的 queue family sharing 配置。
struct SharingConfig {
    VkSharingMode mode = VK_SHARING_MODE_EXCLUSIVE;
    std::vector<std::uint32_t> indices;
};

SharingConfig SelectSharing(std::uint32_t graphicsFamily, std::uint32_t presentFamily);

}  // namespace sparrow::vulkan
