#include "VulkanDevice.h"
#include "VulkanQueue.h"

#include "../../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../../TestSupport/TestHarness.h"

#include <vulkan/vulkan.h>

#include <memory>
#include <string>
#include <vector>

namespace {

sparrow::vulkan::PhysicalDeviceInfo CapableGpu() {
    sparrow::vulkan::PhysicalDeviceInfo info;
    info.stableId = 0;
    info.name = "Test GPU";
    info.apiVersion = VK_API_VERSION_1_3;
    info.extensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    info.dynamicRendering = true;
    info.synchronization2 = true;
    info.queueFamilies = {{0, true, true}};
    info.surfaceSupport = true;
    return info;
}

sparrow::vulkan::QueuePlan SharedQueuePlan() {
    sparrow::vulkan::QueuePlan plan;
    plan.graphicsFamily = 0;
    plan.presentFamily = 0;
    plan.uniqueFamilies = {0};
    return plan;
}

sparrow::vulkan::QueuePlan SplitQueuePlan() {
    sparrow::vulkan::QueuePlan plan;
    plan.graphicsFamily = 0;
    plan.presentFamily = 1;
    plan.uniqueFamilies = {0, 1};
    return plan;
}

}  // namespace

SP_TEST(device_enables_swapchain_and_dynamic_rendering) {
    sparrow::test::FakeVulkanDeviceApi api;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    auto d = sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, api, commandApi, bufferApi, pipelineApi, CapableGpu(), SharedQueuePlan());
    SP_CHECK(d && api.enabledExtensions == std::vector<std::string>{VK_KHR_SWAPCHAIN_EXTENSION_NAME});
    SP_CHECK(api.dynamicRenderingEnabled);
    SP_CHECK(api.synchronization2Enabled);
}

SP_TEST(device_failure_keeps_vk_result_context) {
    sparrow::test::FakeVulkanDeviceApi api;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    api.createResult = VK_ERROR_INITIALIZATION_FAILED;
    auto d = sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, api, commandApi, bufferApi, pipelineApi, CapableGpu(), SharedQueuePlan());
    SP_CHECK(!d && d.ErrorValue().context.find("vkCreateDevice") != std::string::npos);
}

SP_TEST(device_wait_idle_then_destroy) {
    sparrow::test::FakeVulkanDeviceApi api;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    {
        auto d = sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, api, commandApi, bufferApi, pipelineApi, CapableGpu(), SharedQueuePlan()).Value();
        SP_CHECK(d);
    }
    SP_CHECK(api.events_ == std::vector<std::string>{"WaitIdle", "DestroyDevice"});
}

SP_TEST(queue_wait_idle_after_device_destroy_is_invalid_state) {
    sparrow::test::FakeVulkanDeviceApi api;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    std::unique_ptr<sparrow::vulkan::VulkanQueue> queue;
    {
        auto d = sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, api, commandApi, bufferApi, pipelineApi, CapableGpu(), SharedQueuePlan()).Value();
        queue = d->CreateVulkanGraphicsQueue();
    }
    auto result = queue->WaitIdle();
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::InvalidState);
}

SP_TEST(queue_wait_idle_succeeds_while_device_alive) {
    sparrow::test::FakeVulkanDeviceApi api;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    auto d = sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, api, commandApi, bufferApi, pipelineApi, CapableGpu(), SharedQueuePlan()).Value();
    auto queue = d->CreateVulkanGraphicsQueue();
    SP_CHECK(queue->WaitIdle());
}
