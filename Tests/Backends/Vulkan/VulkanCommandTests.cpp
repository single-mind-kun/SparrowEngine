#include "VulkanCommandList.h"
#include "VulkanDevice.h"
#include "VulkanQueue.h"
#include "VulkanSynchronization.h"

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

struct Fixture {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    std::unique_ptr<sparrow::vulkan::VulkanDevice> device;

    Fixture() {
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
        device = sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, info, plan).Value();
    }
};

}  // namespace

SP_TEST(vulkan_command_list_forwards_legal_transitions) {
    Fixture fx;
    auto c = fx.device->CreateCommandList().Value();
    c->Reset();
    c->Begin();
    c->End();
    SP_CHECK(c->State() == sparrow::rhi::CommandListState::Executable);
    SP_CHECK(fx.commandApi.events_.back() == "EndBuffer");
}

SP_TEST(fence_maps_timeout_without_invalidating) {
    Fixture fx;
    auto f = fx.device->CreateFence().Value();
    fx.commandApi.waitResult = VK_TIMEOUT;
    SP_CHECK(f->Wait(100) == sparrow::rhi::FenceWaitStatus::Timeout && f->IsValid());
}

SP_TEST(fence_wait_success) {
    Fixture fx;
    auto f = fx.device->CreateFence().Value();
    fx.commandApi.waitResult = VK_SUCCESS;
    SP_CHECK(f->Wait(100) == sparrow::rhi::FenceWaitStatus::Success && f->IsSignaled());
}

SP_TEST(submit_marks_command_pending_until_fence_completes) {
    Fixture fx;
    auto cmd = fx.device->CreateCommandList().Value();
    cmd->Reset();
    cmd->Begin();
    cmd->End();
    auto queue = fx.device->CreateVulkanGraphicsQueue();
    auto fence = fx.device->CreateFence().Value();
    sparrow::rhi::QueueSubmitDesc desc;
    desc.commandLists = {cmd.get()};
    desc.completionFence = fence.get();
    SP_CHECK(queue->Submit(desc));
    SP_CHECK(cmd->State() == sparrow::rhi::CommandListState::Pending);
    SP_CHECK(!cmd->Reset());
    fx.commandApi.waitResult = VK_SUCCESS;
    SP_CHECK(fence->Wait(1000) == sparrow::rhi::FenceWaitStatus::Success);
    SP_CHECK(cmd->Reset());
}
