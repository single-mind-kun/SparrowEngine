#include <Sparrow/RHI/UploadQueue.h>

#include "VulkanDevice.h"

#include "../Fakes/RHI/FakeDevice.h"
#include "../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../TestSupport/TestHarness.h"

#include <algorithm>
#include <array>

namespace {

using namespace sparrow;
using namespace sparrow::rhi;

}  // namespace

SP_TEST(upload_queue_rejects_short_row_pitch_and_leaves_batch_empty) {
    test::FakeDevice device;
    auto queue = device.CreateUploadQueue().Value();
    auto texture = device.CreateTexture({TextureDimension::Texture2D, TextureFormat::Rgba8Unorm,
        TextureUsage::CopyDst | TextureUsage::Sampled, {8, 4, 1}}).Value();
    std::array<std::byte, 128> source{};
    TextureUploadRegion region{};
    region.extent = {8, 4, 1};
    region.rowPitch = 24;
    const auto result = queue->EnqueueTexture(*texture, region, source.data(), source.size());
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
    const auto submit = queue->Submit();
    SP_CHECK(!submit && submit.ErrorValue().code == ErrorCode::InvalidState);
    SP_CHECK(device.UploadControl().submitCalls == 0);
}

SP_TEST(upload_queue_owns_input_and_batches_gpu_only_buffer_regions) {
    test::FakeDevice device;
    auto queue = device.CreateUploadQueue().Value();
    auto buffer = device.CreateBuffer({32, BufferUsage::CopyDst, MemoryAccess::GpuOnly}).Value();
    std::array<std::byte, 4> source{};
    source.fill(std::byte{0x12});
    SP_CHECK(queue->EnqueueBuffer(*buffer, 4, source.data(), source.size()));
    source.fill(std::byte{0x34});
    SP_CHECK(queue->EnqueueBuffer(*buffer, 24, source.data(), source.size()));
    source.fill(std::byte{0x56});

    const auto ticket = queue->Submit().Value();
    SP_CHECK(device.UploadControl().submitCalls == 1);
    SP_CHECK(!queue->Poll(ticket).Value());
    device.UploadControl().signal = true;
    SP_CHECK(queue->Poll(ticket).Value());
    const auto& bytes = static_cast<test::FakeBuffer&>(*buffer).Bytes();
    SP_CHECK(std::all_of(bytes.begin() + 4, bytes.begin() + 8, [](std::byte v) { return v == std::byte{0x12}; }));
    SP_CHECK(std::all_of(bytes.begin() + 24, bytes.begin() + 28, [](std::byte v) { return v == std::byte{0x34}; }));
    SP_CHECK(bytes[8] == std::byte{});
}

SP_TEST(upload_queue_preserves_batch_for_retry_and_retires_once) {
    test::FakeDevice device;
    auto queue = device.CreateUploadQueue().Value();
    auto buffer = device.CreateBuffer({32, BufferUsage::CopyDst}).Value();
    std::weak_ptr<const std::vector<std::byte>> target = static_cast<test::FakeBuffer&>(*buffer).RetainStorage();
    const std::array<std::byte, 4> source{};
    SP_CHECK(queue->EnqueueBuffer(*buffer, 0, source.data(), source.size()));
    buffer.reset();

    auto& control = device.UploadControl();
    control.failSubmit = true;
    const auto failed = queue->Submit();
    SP_CHECK(!failed && failed.ErrorValue().code == ErrorCode::BackendFailure);
    SP_CHECK(!target.expired() && control.retiredBatches == 0);
    control.failSubmit = false;
    const auto ticket = queue->Submit().Value();
    SP_CHECK(ticket.value == 1 && control.submitCalls == 2);
    SP_CHECK(!queue->Poll(ticket).Value());
    SP_CHECK(!target.expired() && control.retiredBatches == 0);
    control.signal = true;
    SP_CHECK(queue->Poll(ticket).Value() && queue->Poll(ticket).Value());
    SP_CHECK(target.expired() && control.retiredBatches == 1);
}

SP_TEST(vulkan_upload_queue_records_one_batch_and_retains_targets_until_fence_signals) {
    test::FakeVulkanDeviceApi deviceApi;
    test::FakeVulkanCommandApi commandApi;
    test::FakeVulkanBufferApi bufferApi;
    test::FakeVulkanPipelineApi pipelineApi;
    bufferApi.memoryTypeBits = 1;
    bufferApi.memoryProperties.memoryTypeCount = 1;
    bufferApi.memoryProperties.memoryTypes[0].propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    vulkan::QueuePlan plan;
    plan.uniqueFamilies = {0};
    auto device = vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, {}, plan).Value();
    auto queue = device->CreateUploadQueue().Value();
    auto otherQueue = device->CreateUploadQueue().Value();
    auto buffer = device->CreateBuffer({32, BufferUsage::CopyDst, MemoryAccess::GpuOnly}).Value();
    const std::array<std::byte, 4> source{std::byte{0x12}};
    SP_CHECK(queue->EnqueueBuffer(*buffer, 4, source.data(), source.size()));
    SP_CHECK(queue->EnqueueBuffer(*buffer, 24, source.data(), source.size()));
    buffer.reset();

    commandApi.submitResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    SP_CHECK(!queue->Submit());
    SP_CHECK(bufferApi.liveAllocations == 1);
    commandApi.submitResult = VK_SUCCESS;
    commandApi.waitResult = VK_TIMEOUT;
    auto ticket = queue->Submit().Value();
    SP_CHECK(ticket.value == 1);
    SP_CHECK(commandApi.bufferCopies.size() == 4);
    SP_CHECK(commandApi.bufferCopies[2].srcOffset == 0 && commandApi.bufferCopies[2].dstOffset == 4);
    SP_CHECK(commandApi.bufferCopies[3].srcOffset == 4 && commandApi.bufferCopies[3].dstOffset == 24);
    SP_CHECK(bufferApi.flushSize == 8 && bufferApi.mappedStorage[0] == source[0] && bufferApi.mappedStorage[4] == source[0]);
    SP_CHECK(!otherQueue->Poll(ticket));
    SP_CHECK(!queue->Poll(ticket).Value() && bufferApi.liveAllocations == 2);
    commandApi.waitResult = VK_SUCCESS;
    SP_CHECK(queue->Poll(ticket).Value() && queue->Poll(ticket).Value() && bufferApi.liveAllocations == 0);
    device.reset();
    SP_CHECK(!queue->Poll(ticket));
}
