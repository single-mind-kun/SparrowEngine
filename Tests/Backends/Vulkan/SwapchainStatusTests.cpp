#include "VulkanDevice.h"
#include "VulkanQueue.h"
#include "VulkanSwapchain.h"

#include "../../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../../Fakes/Vulkan/FakeVulkanSwapchainApi.h"
#include "../../TestSupport/TestHarness.h"

#include <vulkan/vulkan.h>

#include <memory>

namespace {

sparrow::rhi::SwapchainDesc ValidDesc() {
    sparrow::rhi::SwapchainDesc desc;
    desc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    desc.presentMode = sparrow::rhi::PresentMode::Mailbox;
    desc.extent = {800, 600};
    desc.imageCount = 3;
    return desc;
}

std::unique_ptr<sparrow::vulkan::VulkanSwapchain> MakeSwapchain(sparrow::test::FakeVulkanSwapchainApi& api) {
    return sparrow::vulkan::VulkanSwapchain::Create(api, reinterpret_cast<VkDevice>(0x1), reinterpret_cast<VkSurfaceKHR>(0x2), 0, 0, ValidDesc()).Value();
}

std::unique_ptr<sparrow::vulkan::VulkanDevice> MakeDevice(sparrow::test::FakeVulkanDeviceApi& deviceApi, sparrow::test::FakeVulkanCommandApi& commandApi, sparrow::test::FakeVulkanBufferApi& bufferApi, sparrow::test::FakeVulkanPipelineApi& pipelineApi) {
    sparrow::vulkan::PhysicalDeviceInfo info;
    info.stableId = 0;
    info.name = "Test";
    info.apiVersion = VK_API_VERSION_1_3;
    info.extensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    info.dynamicRendering = true;
    info.queueFamilies = {{0, true, true}};
    info.surfaceSupport = true;
    sparrow::vulkan::QueuePlan plan;
    plan.graphicsFamily = 0;
    plan.presentFamily = 0;
    plan.uniqueFamilies = {0};
    return sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, info, plan).Value();
}

}  // namespace

SP_TEST(acquire_out_of_date_has_no_image) {
    sparrow::test::FakeVulkanSwapchainApi api;
    api.acquireResult = VK_ERROR_OUT_OF_DATE_KHR;
    auto swapchain = MakeSwapchain(api);
    auto r = swapchain->Acquire(api, reinterpret_cast<VkSemaphore>(0x1));
    SP_CHECK(r.status == sparrow::rhi::AcquireStatus::OutOfDate && !r.imageIndex);
}

SP_TEST(acquire_success_has_image) {
    sparrow::test::FakeVulkanSwapchainApi api;
    api.acquireResult = VK_SUCCESS;
    api.acquireIndex = 1;
    auto swapchain = MakeSwapchain(api);
    auto r = swapchain->Acquire(api, reinterpret_cast<VkSemaphore>(0x1));
    SP_CHECK(r.status == sparrow::rhi::AcquireStatus::Success && r.imageIndex && *r.imageIndex == 1);
}

SP_TEST(present_suboptimal_is_recoverable) {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    auto device = MakeDevice(deviceApi, commandApi, bufferApi, pipelineApi);
    auto queue = device->CreateVulkanGraphicsQueue();
    sparrow::test::FakeVulkanSwapchainApi swapchainApi;
    swapchainApi.presentResult = VK_SUBOPTIMAL_KHR;
    SP_CHECK(queue->Present(swapchainApi, reinterpret_cast<VkSwapchainKHR>(0x1), 0, reinterpret_cast<VkSemaphore>(0x2)) == sparrow::rhi::PresentStatus::Suboptimal);
}

SP_TEST(present_success) {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    auto device = MakeDevice(deviceApi, commandApi, bufferApi, pipelineApi);
    auto queue = device->CreateVulkanGraphicsQueue();
    sparrow::test::FakeVulkanSwapchainApi swapchainApi;
    swapchainApi.presentResult = VK_SUCCESS;
    SP_CHECK(queue->Present(swapchainApi, reinterpret_cast<VkSwapchainKHR>(0x1), 0, reinterpret_cast<VkSemaphore>(0x2)) == sparrow::rhi::PresentStatus::Success);
}
