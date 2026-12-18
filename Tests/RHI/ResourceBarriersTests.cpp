#include <Sparrow/RHI/ResourceBarrier.h>

#include "VulkanDevice.h"

#include "../Fakes/RHI/FakeDevice.h"
#include "../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../TestSupport/TestHarness.h"

namespace {

using namespace sparrow;
using namespace sparrow::rhi;

}  // namespace

SP_TEST(texture_barriers_track_individual_mips_and_validate_a_batch_atomically) {
    test::FakeDevice device;
    auto texture = device.CreateTexture({TextureDimension::Texture2D, TextureFormat::Rgba8Unorm,
        TextureUsage::CopyDst | TextureUsage::Sampled, {8, 8, 1}, 2, 1}).Value();
    auto command = device.CreateCommandList().Value();
    SP_CHECK(command->Begin());
    SP_CHECK(command->Barrier({{}, {{texture.get(), {1, 1, 0, 1}, ResourceState::Undefined, ResourceState::CopyDst}}, {}}));
    auto invalid = command->Barrier({{}, {
        {texture.get(), {1, 1, 0, 1}, ResourceState::CopyDst, ResourceState::ShaderRead},
        {texture.get(), {2, 1, 0, 1}, ResourceState::Undefined, ResourceState::CopyDst}}, {}});
    SP_CHECK(!invalid && invalid.ErrorValue().code == ErrorCode::OutOfRange);
    auto wrong = command->Barrier({{}, {{texture.get(), {1, 1, 0, 1}, ResourceState::Undefined, ResourceState::ShaderRead}}, {}});
    SP_CHECK(!wrong && wrong.ErrorValue().code == ErrorCode::InvalidState);
    SP_CHECK(command->Barrier({{}, {{texture.get(), {1, 1, 0, 1}, ResourceState::CopyDst, ResourceState::ShaderRead}}, {}}));
    SP_CHECK(command->End());
    auto queue = device.CreateQueue();
    SP_CHECK(queue->Submit({{command.get()}}));
    SP_CHECK(device.TextureState(*texture, 0, 0) == ResourceState::Undefined);
    SP_CHECK(device.TextureState(*texture, 1, 0) == ResourceState::ShaderRead);
}

SP_TEST(submit_failure_or_order_conflict_does_not_publish_buffer_states) {
    test::FakeDevice device;
    auto buffer = device.CreateBuffer({32, BufferUsage::CopyDst | BufferUsage::Vertex}).Value();
    auto first = device.CreateCommandList().Value();
    auto second = device.CreateCommandList().Value();
    auto queue = device.CreateQueue();
    auto& state = static_cast<test::FakeBuffer&>(*buffer).TrackingState();
    SP_CHECK(first->Begin());
    SP_CHECK(first->Barrier({{{buffer.get(), ResourceState::Undefined, ResourceState::CopyDst}}, {}, {}}));
    SP_CHECK(first->End());
    SP_CHECK(second->Begin());
    SP_CHECK(second->Barrier({{{buffer.get(), ResourceState::Undefined, ResourceState::VertexRead}}, {}, {}}));
    SP_CHECK(second->End());
    const auto conflict = queue->Submit({{first.get(), second.get()}});
    SP_CHECK(!conflict && conflict.ErrorValue().code == ErrorCode::InvalidState);
    SP_CHECK(state.committed == ResourceState::Undefined);

    queue->submitResult = Error{ErrorCode::BackendFailure, "injected submit failure"};
    SP_CHECK(!queue->Submit({{first.get()}}));
    SP_CHECK(state.committed == ResourceState::Undefined);
    queue->submitResult = {};
    SP_CHECK(queue->Submit({{first.get()}}));
    SP_CHECK(state.committed == ResourceState::CopyDst);
}

SP_TEST(swapchain_images_keep_present_state_across_acquisition_and_reset_on_recreation) {
    test::FakeDevice device;
    auto swapchain = std::make_unique<test::FakeSwapchain>(device.OwnerId());
    auto queue = device.CreateQueue();
    auto record = [&](ResourceState expected) {
        auto acquired = swapchain->Acquire(nullptr);
        SP_CHECK(acquired.imageIndex);
        auto image = swapchain->ImageResource(*acquired.imageIndex);
        SP_CHECK(image && image->CurrentState() == expected);
        auto command = device.CreateCommandList().Value();
        SP_CHECK(command->Begin());
        SP_CHECK(command->Barrier({{}, {}, {{image, expected, ResourceState::ColorAttachment}}}));
        SP_CHECK(command->Barrier({{}, {}, {{image, ResourceState::ColorAttachment, ResourceState::Present}}}));
        SP_CHECK(command->End());
        SP_CHECK(queue->Submit({{command.get()}}));
        SP_CHECK(image->CurrentState() == ResourceState::Present);
    };
    record(ResourceState::Undefined);
    record(ResourceState::Present);
    swapchain = std::make_unique<test::FakeSwapchain>(device.OwnerId());
    record(ResourceState::Undefined);
}

SP_TEST(vulkan_records_sync2_and_discards_unsubmitted_transitions_on_reset) {
    test::FakeVulkanDeviceApi deviceApi;
    test::FakeVulkanCommandApi commandApi;
    test::FakeVulkanBufferApi bufferApi;
    test::FakeVulkanPipelineApi pipelineApi;
    bufferApi.memoryTypeBits = 1;
    bufferApi.memoryProperties.memoryTypeCount = 1;
    bufferApi.memoryProperties.memoryTypes[0].propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    vulkan::QueuePlan plan;
    plan.uniqueFamilies = {0};
    auto device = vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, {}, plan).Value();
    auto buffer = device->CreateBuffer({32, BufferUsage::CopyDst | BufferUsage::Vertex}).Value();
    auto command = device->CreateCommandList().Value();
    auto queue = device->CreateVulkanGraphicsQueue();
    auto state = static_cast<const vulkan::VulkanBuffer&>(*buffer).TrackingState();

    SP_CHECK(deviceApi.synchronization2Enabled);
    SP_CHECK(command->Begin());
    SP_CHECK(command->Barrier({{{buffer.get(), ResourceState::Undefined, ResourceState::VertexRead}}, {}, {}}));
    SP_CHECK(command->End() && command->Reset() && command->Begin());
    SP_CHECK(command->Barrier({{{buffer.get(), ResourceState::Undefined, ResourceState::CopyDst}}, {}, {}}));
    SP_CHECK(command->Barrier({{{buffer.get(), ResourceState::CopyDst, ResourceState::CopyDst}}, {}, {}}));
    SP_CHECK(command->End());
    const auto& barrier = commandApi.bufferBarriers.back();
    SP_CHECK(barrier.size == VK_WHOLE_SIZE && barrier.srcAccessMask == VK_ACCESS_2_TRANSFER_WRITE_BIT);
    SP_CHECK(barrier.dstAccessMask == VK_ACCESS_2_TRANSFER_WRITE_BIT);

    commandApi.submitResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    SP_CHECK(!queue->Submit({{command.get()}}) && state->committed == ResourceState::Undefined);
    commandApi.submitResult = VK_SUCCESS;
    SP_CHECK(queue->Submit({{command.get()}}) && state->committed == ResourceState::CopyDst);
}
