#include <Sparrow/RHI/ResourceView.h>

#include "VulkanDevice.h"

#include "../Fakes/RHI/FakeDevice.h"
#include "../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../TestSupport/TestHarness.h"

#include <limits>
#include <string>
#include <vector>

namespace {

using namespace sparrow::rhi;
using sparrow::ErrorCode;

struct DeviceFixture {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;

    std::unique_ptr<sparrow::vulkan::VulkanDevice> CreateDevice() {
        bufferApi.memoryTypeBits = 1;
        bufferApi.memoryProperties.memoryTypeCount = 1;
        bufferApi.memoryProperties.memoryTypes[0].propertyFlags =
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        const sparrow::vulkan::PhysicalDeviceInfo adapter;
        sparrow::vulkan::QueuePlan queues;
        queues.uniqueFamilies = {0};
        return sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, adapter, queues).Value();
    }
};

}  // namespace

SP_TEST(storage_texture_view_rejects_srgb_depth_and_multiple_mips) {
    sparrow::test::FakeDevice device;
    for (const auto format : {TextureFormat::Rgba8Srgb, TextureFormat::D32Float}) {
        auto texture = device.CreateTexture({TextureDimension::Texture2D, format, TextureUsage::Sampled, {32, 32, 1}}).Value();
        auto view = device.CreateTextureView(*texture, {
            format == TextureFormat::D32Float ? TextureAspect::Depth : TextureAspect::Color
        }).Value();
        const auto rejected = device.CreateResourceView(*view, ResourceViewType::StorageTexture);
        SP_CHECK(!rejected && rejected.ErrorValue().code == ErrorCode::Unsupported);
        SP_CHECK(device.CreateResourceView(*view, ResourceViewType::SampledTexture));
    }

    auto texture = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::Rgba8Unorm, TextureUsage::Storage, {32, 32, 1}, 2
    }).Value();
    auto allMips = device.CreateTextureView(*texture, {TextureAspect::Color, 0, 2}).Value();
    const auto rejected = device.CreateResourceView(*allMips, ResourceViewType::StorageTexture);
    SP_CHECK(!rejected && rejected.ErrorValue().code == ErrorCode::InvalidArgument);
    auto oneMip = device.CreateTextureView(*texture, {TextureAspect::Color, 1}).Value();
    auto storage = device.CreateResourceView(*oneMip, ResourceViewType::StorageTexture).Value();
    oneMip.reset();
    texture.reset();
    SP_CHECK(storage->Type() == ResourceViewType::StorageTexture);
}

SP_TEST(buffer_views_validate_range_alignment_limits_and_usage) {
    sparrow::test::FakeDevice fake;
    DeviceFixture fixture;
    fixture.bufferApi.constantBufferAlignment = 16;
    fixture.bufferApi.storageBufferAlignment = 4;
    fixture.bufferApi.constantBufferMaxRange = 128;
    fixture.bufferApi.storageBufferMaxRange = 256;
    auto vulkan = fixture.CreateDevice();
    for (auto* device : {static_cast<IDevice*>(&fake), static_cast<IDevice*>(vulkan.get())}) {
        auto buffer = device->CreateBuffer({256, BufferUsage::Constant}).Value();
        auto result = device->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 240, 32});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::OutOfRange);
        result = device->CreateResourceView(*buffer, {
            ResourceViewType::ConstantBuffer, 16, std::numeric_limits<std::uint64_t>::max()
        });
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::OutOfRange);
        result = device->CreateResourceView(*buffer, {ResourceViewType::StorageBuffer, 0, 32});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
        const std::byte sample[]{std::byte{42}};
        SP_CHECK(buffer->Upload(1, sample, 1));
    }
    auto constants = vulkan->CreateBuffer({256, BufferUsage::Constant}).Value();
    SP_CHECK(fixture.bufferApi.lastUsage == VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
    auto invalid = vulkan->CreateResourceView(*constants, {ResourceViewType::ConstantBuffer, 4, 16});
    SP_CHECK(!invalid && invalid.ErrorValue().code == ErrorCode::InvalidArgument);
    invalid = vulkan->CreateResourceView(*constants, {ResourceViewType::ConstantBuffer, 0, 129});
    SP_CHECK(!invalid && invalid.ErrorValue().code == ErrorCode::OutOfRange);
    SP_CHECK(vulkan->CreateResourceView(*constants, {ResourceViewType::ConstantBuffer, 16, 128}));
    auto storage = vulkan->CreateBuffer({256, BufferUsage::Storage}).Value();
    SP_CHECK(fixture.bufferApi.lastUsage == VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    SP_CHECK(vulkan->CreateResourceView(*storage, {ResourceViewType::StorageBuffer, 4, 252}));
}

SP_TEST(buffer_views_own_allocation_until_last_release_and_reject_foreign_resources) {
    DeviceFixture fixture;
    DeviceFixture otherFixture;
    auto device = fixture.CreateDevice();
    auto other = otherFixture.CreateDevice();
    auto buffer = device->CreateBuffer({256, BufferUsage::Constant}).Value();
    auto foreign = other->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64});
    SP_CHECK(!foreign && foreign.ErrorValue().code == ErrorCode::InvalidHandle);
    auto view = device->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64}).Value();
    buffer.reset();
    SP_CHECK(view->Type() == ResourceViewType::ConstantBuffer);
    SP_CHECK(view->BufferRange() && view->BufferRange()->offset == 0 && view->BufferRange()->size == 64);
    SP_CHECK(fixture.bufferApi.events_ == std::vector<std::string>{"CreateBuffer", "AllocateMemory"});
    view.reset();
    SP_CHECK(fixture.bufferApi.events_ == std::vector<std::string>{"CreateBuffer", "AllocateMemory", "DestroyBuffer", "FreeMemory"});
}

SP_TEST(device_close_retires_allocations_retained_by_resource_views) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    auto buffer = device->CreateBuffer({256, BufferUsage::Constant}).Value();
    auto view = device->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64}).Value();
    device.reset();
    const std::vector<std::string> expected{"CreateBuffer", "AllocateMemory", "DestroyBuffer", "FreeMemory"};
    SP_CHECK(fixture.bufferApi.events_ == expected);
    auto result = buffer->Upload(0, nullptr, 0);
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidHandle);
    buffer.reset();
    view.reset();
    SP_CHECK(fixture.bufferApi.events_ == expected);
}
