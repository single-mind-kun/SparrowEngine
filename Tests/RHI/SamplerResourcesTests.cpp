#include <Sparrow/RHI/Sampler.h>

#include "VulkanDevice.h"

#include "../Fakes/RHI/FakeDevice.h"
#include "../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../TestSupport/TestHarness.h"

#include <limits>

namespace {

using namespace sparrow::rhi;
using sparrow::ErrorCode;

class SamplerApi final : public sparrow::vulkan::IVulkanSamplerApi {
public:
    VkResult CreateSampler(VkDevice, const VkSamplerCreateInfo* info, VkSampler* out) override {
        ++creates;
        last = *info;
        if (createResult == VK_SUCCESS) {
            *out = reinterpret_cast<VkSampler>(1);
        }
        return createResult;
    }

    void DestroySampler(VkDevice, VkSampler) override { ++destroys; }

    VkSamplerCreateInfo last{};
    VkResult createResult = VK_SUCCESS;
    int creates = 0;
    int destroys = 0;
};

struct DeviceFixture {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    SamplerApi samplerApi;

    std::unique_ptr<sparrow::vulkan::VulkanDevice> CreateDevice(bool anisotropy = false) {
        sparrow::vulkan::PhysicalDeviceInfo adapter;
        adapter.samplerAnisotropy = anisotropy;
        adapter.maxSamplerAnisotropy = anisotropy ? 16.0f : 1.0f;
        sparrow::vulkan::QueuePlan plan;
        plan.uniqueFamilies = {0};
        return sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, adapter, plan,
            sparrow::vulkan::DefaultVulkanTextureApi(), samplerApi).Value();
    }
};

}  // namespace

SP_TEST(sampler_rejects_nonfinite_reversed_lod_and_invalid_enums) {
    sparrow::test::FakeDevice fake;
    DeviceFixture fixture;
    auto vulkan = fixture.CreateDevice();
    for (auto* device : {static_cast<IDevice*>(&fake), static_cast<IDevice*>(vulkan.get())}) {
        SamplerDesc desc;
        desc.minLod = 1.0f;
        auto result = device->CreateSampler(desc);
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
        desc.minLod = 0.0f;
        desc.maxLod = std::numeric_limits<float>::quiet_NaN();
        result = device->CreateSampler(desc);
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
        desc.maxLod = 2.0f;
        desc.magFilter = static_cast<SamplerFilter>(-1);
        result = device->CreateSampler(desc);
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
    }
    SP_CHECK(fixture.samplerApi.creates == 0);
}

SP_TEST(disabled_anisotropy_preserves_ordinary_sampler_creation) {
    sparrow::test::FakeDevice fake;
    DeviceFixture fixture;
    auto vulkan = fixture.CreateDevice();
    for (auto* device : {static_cast<IDevice*>(&fake), static_cast<IDevice*>(vulkan.get())}) {
        SamplerDesc desc;
        desc.maxAnisotropy = 8.0f;
        auto result = device->CreateSampler(desc);
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::Unsupported);
        SP_CHECK(device->CreateSampler({}));
    }
    SP_CHECK(!fixture.deviceApi.samplerAnisotropyEnabled);
    SP_CHECK(fixture.samplerApi.creates == 1 && fixture.samplerApi.last.anisotropyEnable == VK_FALSE);
}

SP_TEST(sampler_validates_anisotropy_limit_and_maps_independent_parameters) {
    sparrow::test::FakeDevice fake;
    fake.SetSamplerAnisotropyLimit(16.0f);
    DeviceFixture fixture;
    auto device = fixture.CreateDevice(true);
    SP_CHECK(fixture.deviceApi.samplerAnisotropyEnabled);
    SamplerDesc desc;
    desc.maxAnisotropy = 32.0f;
    auto outOfRange = device->CreateSampler(desc);
    SP_CHECK(!outOfRange && outOfRange.ErrorValue().code == ErrorCode::InvalidArgument);
    outOfRange = fake.CreateSampler(desc);
    SP_CHECK(!outOfRange && outOfRange.ErrorValue().code == ErrorCode::InvalidArgument);
    SP_CHECK(fixture.samplerApi.creates == 0);
    desc.maxAnisotropy = 8.0f;
    desc.magFilter = SamplerFilter::Linear;
    desc.mipFilter = SamplerFilter::Linear;
    desc.addressU = SamplerAddressMode::Repeat;
    desc.addressW = SamplerAddressMode::MirrorRepeat;
    desc.minLod = 1.0f;
    desc.maxLod = 7.0f;
    SP_CHECK(fake.CreateSampler(desc));
    auto sampler = device->CreateSampler(desc).Value();
    const auto& native = fixture.samplerApi.last;
    SP_CHECK(native.anisotropyEnable == VK_TRUE && native.maxAnisotropy == 8.0f);
    SP_CHECK(native.minFilter == VK_FILTER_NEAREST && native.magFilter == VK_FILTER_LINEAR);
    SP_CHECK(native.mipmapMode == VK_SAMPLER_MIPMAP_MODE_LINEAR);
    SP_CHECK(native.addressModeU == VK_SAMPLER_ADDRESS_MODE_REPEAT);
    SP_CHECK(native.addressModeV == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    SP_CHECK(native.addressModeW == VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT);
    SP_CHECK(native.minLod == 1.0f && native.maxLod == 7.0f);
    SP_CHECK(sampler->Description().maxAnisotropy == 8.0f);
    sampler.reset();
    SP_CHECK(fixture.samplerApi.destroys == 1);
}

SP_TEST(vulkan_sampler_failure_and_device_close_destroy_only_live_samplers) {
    DeviceFixture fixture;
    auto device = fixture.CreateDevice();
    fixture.samplerApi.createResult = VK_ERROR_OUT_OF_HOST_MEMORY;
    auto failed = device->CreateSampler({});
    SP_CHECK(!failed && failed.ErrorValue().code == ErrorCode::BackendFailure);
    SP_CHECK(fixture.samplerApi.destroys == 0);
    fixture.samplerApi.createResult = VK_SUCCESS;
    auto sampler = device->CreateSampler({}).Value();
    device.reset();
    SP_CHECK(fixture.samplerApi.destroys == 1);
    sampler.reset();
    SP_CHECK(fixture.samplerApi.destroys == 1);
}
