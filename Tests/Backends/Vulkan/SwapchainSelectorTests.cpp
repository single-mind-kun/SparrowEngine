#include "SwapchainSelector.h"

#include "../../TestSupport/TestHarness.h"

#include <Sparrow/RHI/Swapchain.h>

#include <cstdint>
#include <vector>

namespace {

using sparrow::vulkan::SurfaceCapabilities;
using sparrow::rhi::ColorFormat;
using sparrow::rhi::Extent2D;
using sparrow::rhi::PresentMode;

SurfaceCapabilities Capabilities(std::uint32_t minCount, std::uint32_t maxCount, Extent2D minExtent, Extent2D maxExtent) {
    SurfaceCapabilities caps;
    caps.minImageCount = minCount;
    caps.maxImageCount = maxCount;
    caps.minImageExtent = minExtent;
    caps.maxImageExtent = maxExtent;
    return caps;
}

SurfaceCapabilities DefaultCaps() {
    return Capabilities(2, 3, {1, 1}, {1920, 1080});
}

}  // namespace

SP_TEST(selector_prefers_bgra_srgb_mailbox_and_clamps_extent) {
    auto caps = Capabilities(2, 3, Extent2D{64, 64}, Extent2D{1920, 1080});
    auto s = sparrow::vulkan::SelectSwapchain(caps, {ColorFormat::Rgba8Unorm, ColorFormat::Bgra8Srgb}, {PresentMode::Fifo, PresentMode::Mailbox}, Extent2D{4000, 10});
    SP_CHECK(s.format == ColorFormat::Bgra8Srgb && s.presentMode == PresentMode::Mailbox);
    SP_CHECK((s.extent == Extent2D{1920, 64}) && s.imageCount == 3);
}

SP_TEST(selector_falls_back_to_fifo) {
    SP_CHECK(sparrow::vulkan::SelectSwapchain(DefaultCaps(), {ColorFormat::Rgba8Unorm}, {PresentMode::Fifo}, Extent2D{800, 600}).presentMode == PresentMode::Fifo);
}

SP_TEST(shared_family_uses_exclusive) {
    SP_CHECK(sparrow::vulkan::SelectSharing(2, 2).mode == VK_SHARING_MODE_EXCLUSIVE);
}

SP_TEST(split_families_use_concurrent_once_each) {
    auto s = sparrow::vulkan::SelectSharing(4, 1);
    SP_CHECK(s.mode == VK_SHARING_MODE_CONCURRENT && s.indices == std::vector<std::uint32_t>({1, 4}));
}
