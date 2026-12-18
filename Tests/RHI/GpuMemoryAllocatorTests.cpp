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

struct DeviceFixture {
    test::FakeVulkanDeviceApi deviceApi;
    test::FakeVulkanCommandApi commandApi;
    test::FakeVulkanBufferApi bufferApi;
    test::FakeVulkanPipelineApi pipelineApi;

    std::unique_ptr<vulkan::VulkanDevice> CreateDevice() {
        bufferApi.memoryProperties.memoryTypeCount = 2;
        bufferApi.memoryProperties.memoryTypes[0].propertyFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        bufferApi.memoryProperties.memoryTypes[1].propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
        bufferApi.memoryTypeBits = 0b11;
        bufferApi.atomSize = 256;
        vulkan::QueuePlan plan;
        plan.uniqueFamilies = {0};
        return vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, {}, plan).Value();
    }
};

}  // namespace

SP_TEST(gpu_only_buffer_rejects_upload_in_both_backends) {
    test::FakeDevice fake;
    DeviceFixture fixture;
    auto vulkan = fixture.CreateDevice();
    std::array<std::byte, 16> bytes{};
    const BufferDesc gpuDesc{512, BufferUsage::CopyDst, MemoryAccess::GpuOnly};
    const BufferDesc hostDesc{512, BufferUsage::CopySrc};
    auto fakeGpu = fake.CreateBuffer(gpuDesc);
    auto vulkanGpu = vulkan->CreateBuffer(gpuDesc);
    SP_CHECK(fakeGpu && vulkanGpu);
    SP_CHECK(fixture.bufferApi.lastMemoryType == 0);
    auto fakeUpload = fakeGpu.Value()->Upload(0, bytes.data(), bytes.size());
    auto vulkanUpload = vulkanGpu.Value()->Upload(0, bytes.data(), bytes.size());
    SP_CHECK(!fakeUpload && fakeUpload.ErrorValue().code == ErrorCode::Unsupported);
    SP_CHECK(!vulkanUpload && vulkanUpload.ErrorValue().code == ErrorCode::Unsupported);
    SP_CHECK(fixture.bufferApi.mapCalls == 0);

    auto fakeHost = fake.CreateBuffer(hostDesc);
    auto vulkanHost = vulkan->CreateBuffer(hostDesc);
    SP_CHECK(fakeHost && fakeHost.Value()->Upload(0, bytes.data(), bytes.size()));
    SP_CHECK(vulkanHost && vulkanHost.Value()->Upload(0, bytes.data(), bytes.size()));
    SP_CHECK(fixture.bufferApi.lastMemoryType == 1);
}

SP_TEST(non_coherent_upload_flushes_written_bytes_and_unmaps_on_failure) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    auto buffer = device->CreateBuffer({1024, BufferUsage::CopySrc}).Value();
    std::array<std::byte, 20> bytes{};
    bytes.fill(std::byte{0x53});
    SP_CHECK(buffer->Upload(503, bytes.data(), bytes.size()));
    SP_CHECK(std::equal(bytes.begin(), bytes.end(), fixture.bufferApi.mappedStorage.begin() + 503));
    SP_CHECK(fixture.bufferApi.flushOffset == 256 && fixture.bufferApi.flushSize == 512);
    SP_CHECK(fixture.bufferApi.unmapCalls == 1);

    fixture.bufferApi.flushResult = VK_ERROR_DEVICE_LOST;
    const auto result = buffer->Upload(503, bytes.data(), bytes.size());
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::BackendFailure);
    SP_CHECK(fixture.bufferApi.unmapCalls == 2);
}

SP_TEST(allocation_failure_rolls_back_and_device_closes_allocator_after_resources) {
    DeviceFixture fixture;
    std::vector<std::string> events;
    fixture.deviceApi.allocationLifecycle = &events;
    auto device = fixture.CreateDevice();
    auto retained = device->CreateBuffer({32, BufferUsage::Vertex}).Value();
    fixture.bufferApi.allocateResult = VK_ERROR_OUT_OF_DEVICE_MEMORY;
    auto failed = device->CreateBuffer({32, BufferUsage::Vertex});
    SP_CHECK(!failed && failed.ErrorValue().code == ErrorCode::BackendFailure);
    SP_CHECK(fixture.bufferApi.liveBuffers == 1 && fixture.bufferApi.liveAllocations == 1);

    device.reset();
    SP_CHECK(fixture.bufferApi.liveBuffers == 0 && fixture.bufferApi.liveAllocations == 0);
    SP_CHECK(events == std::vector<std::string>{"DestroyAllocation", "DestroyAllocator", "DestroyDevice"});
    std::byte value{};
    auto stale = retained->Upload(0, &value, 1);
    SP_CHECK(!stale && stale.ErrorValue().code == ErrorCode::InvalidHandle);
    retained.reset();
    SP_CHECK(events.size() == 3);
}
