#include "VulkanSwapchain.h"

#include "../../Fakes/Vulkan/FakeVulkanSwapchainApi.h"
#include "../../TestSupport/TestHarness.h"

#include <vulkan/vulkan.h>

#include <string>
#include <vector>

namespace {

VkImage I(std::uintptr_t value) {
    return reinterpret_cast<VkImage>(value);
}

sparrow::rhi::SwapchainDesc ValidDesc() {
    sparrow::rhi::SwapchainDesc desc;
    desc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    desc.presentMode = sparrow::rhi::PresentMode::Mailbox;
    desc.extent = {800, 600};
    desc.imageCount = 3;
    return desc;
}

}  // namespace

SP_TEST(swapchain_creates_view_for_every_returned_image) {
    sparrow::test::FakeVulkanSwapchainApi api;
    api.images_ = {I(1), I(2), I(3)};
    auto s = sparrow::vulkan::VulkanSwapchain::Create(api, reinterpret_cast<VkDevice>(0x1), reinterpret_cast<VkSurfaceKHR>(0x2), 0, 0, ValidDesc());
    SP_CHECK(s && s.Value()->ImageCount() == 3 && api.createViewCalls == 3);
}

SP_TEST(view_failure_cleans_previous_views_then_swapchain) {
    sparrow::test::FakeVulkanSwapchainApi api;
    api.images_ = {I(1), I(2), I(3)};
    api.failViewIndex = 1;
    SP_CHECK(!sparrow::vulkan::VulkanSwapchain::Create(api, reinterpret_cast<VkDevice>(0x1), reinterpret_cast<VkSurfaceKHR>(0x2), 0, 0, ValidDesc()));
    SP_CHECK(api.events_ == std::vector<std::string>{"CreateSwapchain", "CreateView0", "CreateView1", "DestroyView0", "DestroySwapchain"});
}
