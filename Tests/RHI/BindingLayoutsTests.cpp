#include <Sparrow/RHI/BindingLayout.h>

#include "VulkanDevice.h"

#include "../Fakes/RHI/FakeDevice.h"
#include "../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../TestSupport/TestHarness.h"

namespace {

using namespace sparrow::rhi;
using sparrow::ErrorCode;

struct DeviceFixture {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;

    std::unique_ptr<sparrow::vulkan::VulkanDevice> Create() {
        sparrow::vulkan::QueuePlan queues;
        queues.uniqueFamilies = {0};
        return sparrow::vulkan::VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, {}, queues).Value();
    }
};

constexpr BindingSlotDesc Slot(std::uint32_t binding) {
    return {binding, BindingKind::ConstantBuffer, 1, ShaderVisibility::Vertex, true};
}

}  // namespace

SP_TEST(layout_rejects_duplicate_zero_count_and_dynamic_sampler) {
    sparrow::test::FakeDevice fake;
    DeviceFixture fixture;
    auto vulkan = fixture.Create();
    for (auto* device : {static_cast<IDevice*>(&fake), static_cast<IDevice*>(vulkan.get())}) {
        auto result = device->CreateBindingLayout({{Slot(3), Slot(3)}});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
        auto slot = Slot(3);
        slot.kind = BindingKind::Sampler;
        result = device->CreateBindingLayout({{slot}});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
        slot.dynamicOffset = false;
        slot.count = 0;
        result = device->CreateBindingLayout({{slot}});
        SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
    }
    SP_CHECK(fixture.pipelineApi.descriptorLayoutCreates == 0);
}

SP_TEST(layout_signature_is_normalized_by_binding_number) {
    sparrow::test::FakeDevice fake;
    auto first = fake.CreateBindingLayout({{Slot(5), Slot(1)}}).Value();
    auto second = fake.CreateBindingLayout({{Slot(1), Slot(5)}}).Value();
    SP_CHECK(first->Description() == second->Description());
    SP_CHECK(first->Description().slots[0].binding == 1 && first->Description().slots[1].binding == 5);
}

SP_TEST(vulkan_pipeline_preserves_set_order_and_layout_lifetime) {
    DeviceFixture fixture;
    auto device = fixture.Create();
    const std::uint32_t spirv = 0x07230203u;
    const auto* code = reinterpret_cast<const std::byte*>(&spirv);
    auto vertex = device->CreateShaderModule({ShaderStage::Vertex, code, sizeof(spirv)}).Value();
    auto fragment = device->CreateShaderModule({ShaderStage::Fragment, code, sizeof(spirv)}).Value();
    GraphicsPipelineDesc desc;
    desc.vertex = vertex.get();
    desc.fragment = fragment.get();
    desc.colorFormat = ColorFormat::Bgra8Srgb;
    SP_CHECK(device->CreateGraphicsPipeline(desc));
    SP_CHECK(fixture.pipelineApi.setLayouts.empty() && fixture.pipelineApi.pushConstants.empty());

    auto second = device->CreateBindingLayout({{Slot(5)}}).Value();
    const auto secondHandle = fixture.pipelineApi.lastDescriptorLayout;
    auto first = device->CreateBindingLayout({{Slot(1)}}).Value();
    const auto firstHandle = fixture.pipelineApi.lastDescriptorLayout;
    desc.setLayouts = {first.get(), second.get()};
    desc.pushConstants = {{ShaderVisibility::Vertex, 16, 16}, {ShaderVisibility::Fragment, 0, 16}};
    auto pipeline = device->CreateGraphicsPipeline(desc).Value();
    SP_CHECK(fixture.pipelineApi.setLayouts == std::vector<VkDescriptorSetLayout>{firstHandle, secondHandle});
    SP_CHECK(fixture.pipelineApi.descriptorBindings[0].descriptorType == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC);
    SP_CHECK(fixture.pipelineApi.pushConstants.size() == 2);
    SP_CHECK(fixture.pipelineApi.pushConstants[0].stageFlags == VK_SHADER_STAGE_VERTEX_BIT);
    SP_CHECK(fixture.pipelineApi.pushConstants[0].offset == 16 && fixture.pipelineApi.pushConstants[0].size == 16);
    first.reset();
    second.reset();
    SP_CHECK(fixture.pipelineApi.descriptorLayoutDestroys == 0);
    SP_CHECK(pipeline->SetLayout(1)->slots[0].binding == 5);
    pipeline.reset();
    SP_CHECK(fixture.pipelineApi.descriptorLayoutDestroys == 2);
}

SP_TEST(pipeline_rejects_foreign_layouts_and_invalid_push_constant_ranges) {
    DeviceFixture fixture;
    DeviceFixture otherFixture;
    auto device = fixture.Create();
    auto other = otherFixture.Create();
    const std::uint32_t spirv = 0x07230203u;
    const auto* code = reinterpret_cast<const std::byte*>(&spirv);
    auto vertex = device->CreateShaderModule({ShaderStage::Vertex, code, sizeof(spirv)}).Value();
    auto fragment = device->CreateShaderModule({ShaderStage::Fragment, code, sizeof(spirv)}).Value();
    auto foreign = other->CreateBindingLayout({{Slot(1)}}).Value();
    GraphicsPipelineDesc desc;
    desc.vertex = vertex.get();
    desc.fragment = fragment.get();
    desc.colorFormat = ColorFormat::Bgra8Srgb;
    desc.setLayouts = {foreign.get()};
    auto result = device->CreateGraphicsPipeline(desc);
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidHandle);
    desc.setLayouts.clear();
    desc.pushConstants = {{ShaderVisibility::Vertex, 0, 16}, {ShaderVisibility::Vertex, 16, 16}};
    result = device->CreateGraphicsPipeline(desc);
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidPipelineDescription);
    desc.pushConstants = {{ShaderVisibility::Vertex, 128, 4}};
    result = device->CreateGraphicsPipeline(desc);
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidPipelineDescription);
    SP_CHECK(fixture.pipelineApi.pipelineLayoutCreates == 0);
}

SP_TEST(vulkan_pipeline_failure_releases_its_layout_and_preserves_the_set_layout) {
    DeviceFixture fixture;
    auto device = fixture.Create();
    const std::uint32_t spirv = 0x07230203u;
    const auto* code = reinterpret_cast<const std::byte*>(&spirv);
    auto vertex = device->CreateShaderModule({ShaderStage::Vertex, code, sizeof(spirv)}).Value();
    auto fragment = device->CreateShaderModule({ShaderStage::Fragment, code, sizeof(spirv)}).Value();
    auto layout = device->CreateBindingLayout({{Slot(1)}}).Value();
    GraphicsPipelineDesc desc;
    desc.vertex = vertex.get();
    desc.fragment = fragment.get();
    desc.colorFormat = ColorFormat::Bgra8Srgb;
    desc.setLayouts = {layout.get()};
    fixture.pipelineApi.pipelineResult = VK_ERROR_OUT_OF_HOST_MEMORY;
    const auto result = device->CreateGraphicsPipeline(desc);
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::BackendFailure);
    SP_CHECK(fixture.pipelineApi.pipelineLayoutDestroys == 1 && fixture.pipelineApi.descriptorLayoutDestroys == 0);
    fixture.pipelineApi.pipelineResult = VK_SUCCESS;
    SP_CHECK(device->CreateGraphicsPipeline(desc));
}
