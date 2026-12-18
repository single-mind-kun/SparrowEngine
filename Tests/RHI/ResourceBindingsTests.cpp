#include <Sparrow/RHI/ResourceBinding.h>
#include "VulkanDevice.h"

#include "../Fakes/RHI/FakeDevice.h"
#include "../Fakes/Vulkan/FakeVulkanBufferApi.h"
#include "../Fakes/Vulkan/FakeVulkanCommandApi.h"
#include "../Fakes/Vulkan/FakeVulkanDeviceApi.h"
#include "../Fakes/Vulkan/FakeVulkanPipelineApi.h"
#include "../TestSupport/TestHarness.h"

namespace {

using namespace sparrow::rhi;
using namespace sparrow::vulkan;
using sparrow::ErrorCode;

class DescriptorApi final : public IVulkanDescriptorApi {
public:
    VkResult CreatePool(VkDevice, const VkDescriptorPoolCreateInfo*, VkDescriptorPool* out) override {
        *out = reinterpret_cast<VkDescriptorPool>(static_cast<std::uintptr_t>(++pools));
        return VK_SUCCESS;
    }
    void DestroyPool(VkDevice, VkDescriptorPool) override {}
    VkResult AllocateSet(VkDevice, const VkDescriptorSetAllocateInfo*, VkDescriptorSet* out) override {
        if (failNext) {
            failNext = false;
            return VK_ERROR_OUT_OF_POOL_MEMORY;
        }
        *out = reinterpret_cast<VkDescriptorSet>(static_cast<std::uintptr_t>(++sets));
        return VK_SUCCESS;
    }
    VkResult FreeSet(VkDevice, VkDescriptorPool, VkDescriptorSet) override { ++frees; return VK_SUCCESS; }
    void UpdateSets(VkDevice, std::uint32_t, const VkWriteDescriptorSet*) override { ++updates; }

    bool failNext = false;
    int pools = 0;
    int sets = 0;
    int frees = 0;
    int updates = 0;
};

struct Fixture {
    sparrow::test::FakeVulkanDeviceApi deviceApi;
    sparrow::test::FakeVulkanCommandApi commandApi;
    sparrow::test::FakeVulkanBufferApi bufferApi;
    sparrow::test::FakeVulkanPipelineApi pipelineApi;
    DescriptorApi descriptorApi;

    std::unique_ptr<VulkanDevice> Device() {
        bufferApi.memoryTypeBits = 1;
        bufferApi.memoryProperties.memoryTypeCount = 1;
        bufferApi.memoryProperties.memoryTypes[0].propertyFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
        bufferApi.constantBufferAlignment = 256;
        QueuePlan plan;
        plan.uniqueFamilies = {0};
        return VulkanDevice::Create(VK_NULL_HANDLE, deviceApi, commandApi, bufferApi, pipelineApi, {}, plan,
            DefaultVulkanTextureApi(), DefaultVulkanSamplerApi(), descriptorApi).Value();
    }
};

constexpr BindingSlotDesc ConstantSlot(std::uint32_t count) {
    return {3, BindingKind::ConstantBuffer, count, ShaderVisibility::Vertex, true};
}

std::unique_ptr<IGraphicsPipeline> Pipeline(IDevice& device, const IBindingLayout& layout) {
    const std::uint32_t spirv = 0x07230203u;
    const auto* code = reinterpret_cast<const std::byte*>(&spirv);
    auto vertex = device.CreateShaderModule({ShaderStage::Vertex, code, sizeof(spirv)}).Value();
    auto fragment = device.CreateShaderModule({ShaderStage::Fragment, code, sizeof(spirv)}).Value();
    GraphicsPipelineDesc desc;
    desc.vertex = vertex.get();
    desc.fragment = fragment.get();
    desc.colorFormat = ColorFormat::Bgra8Srgb;
    desc.setLayouts = {&layout};
    return device.CreateGraphicsPipeline(desc).Value();
}

}  // namespace

SP_TEST(resource_binding_set_validation_is_atomic) {
    sparrow::test::FakeDevice fake;
    Fixture fixture;
    auto vulkan = fixture.Device();
    for (auto* device : {static_cast<IDevice*>(&fake), static_cast<IDevice*>(vulkan.get())}) {
        auto layout = device->CreateBindingLayout({{ConstantSlot(2)}}).Value();
        auto buffer = device->CreateBuffer({1024, BufferUsage::Constant}).Value();
        auto view = device->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64}).Value();
        const auto partial = device->CreateResourceBindingSet({layout.get(), {{3, 0, view.get(), nullptr}}});
        SP_CHECK(!partial && partial.ErrorValue().code == ErrorCode::InvalidArgument);
    }
    SP_CHECK(fixture.descriptorApi.pools == 0 && fixture.descriptorApi.updates == 0);

    auto layout = vulkan->CreateBindingLayout({{{0, BindingKind::Sampler, 1, ShaderVisibility::Fragment}}}).Value();
    auto foreign = fake.CreateSampler({}).Value();
    const auto rejected = vulkan->CreateResourceBindingSet({layout.get(), {{0, 0, nullptr, foreign.get()}}});
    SP_CHECK(!rejected && rejected.ErrorValue().code == ErrorCode::InvalidHandle);
    SP_CHECK(fixture.descriptorApi.updates == 0);
}

SP_TEST(dynamic_binding_validation_preserves_the_previously_bound_set) {
    Fixture fixture;
    auto device = fixture.Device();
    auto layout = device->CreateBindingLayout({{ConstantSlot(1)}}).Value();
    auto buffer = device->CreateBuffer({1024, BufferUsage::Constant}).Value();
    auto view = device->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64}).Value();
    auto set = device->CreateResourceBindingSet({layout.get(), {{3, 0, view.get(), nullptr}}}).Value();
    auto pipeline = Pipeline(*device, *layout);
    auto command = device->CreateCommandList().Value();
    SP_CHECK(command->Begin());
    SP_CHECK(command->BindPipeline(pipeline.get()));
    SP_CHECK(command->BindResourceSet(0, *set, {256}));
    auto result = command->BindResourceSet(0, *set, {128});
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
    result = command->BindResourceSet(0, *set, {1024});
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::OutOfRange);
    SP_CHECK(fixture.commandApi.descriptorBinds == 1);
    SP_CHECK(fixture.commandApi.dynamicOffsets == std::vector<std::uint32_t>{256});
    SP_CHECK(command->BeginRendering(RenderingTarget{}));
    SP_CHECK(command->Draw(3, 1, 0, 0));
    SP_CHECK(command->EndRendering());
    SP_CHECK(command->End());
}

SP_TEST(descriptor_pool_retry_and_pending_command_retain_descriptor_sets) {
    Fixture fixture;
    auto device = fixture.Device();
    auto layout = device->CreateBindingLayout({{ConstantSlot(1)}}).Value();
    auto buffer = device->CreateBuffer({256, BufferUsage::Constant}).Value();
    auto view = device->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64}).Value();
    fixture.descriptorApi.failNext = true;
    auto set = device->CreateResourceBindingSet({layout.get(), {{3, 0, view.get(), nullptr}}}).Value();
    SP_CHECK(fixture.descriptorApi.pools == 2 && fixture.descriptorApi.sets == 1);
    auto pipeline = Pipeline(*device, *layout);
    auto command = device->CreateCommandList().Value();
    auto queue = device->CreateGraphicsQueue().Value();
    auto fence = device->CreateFence().Value();
    fixture.commandApi.waitResult = VK_SUCCESS;
    SP_CHECK(command->Begin());
    SP_CHECK(command->BindPipeline(pipeline.get()));
    SP_CHECK(command->BindResourceSet(0, *set, {0}));
    SP_CHECK(command->End());
    QueueSubmitDesc submit;
    submit.commandLists = {command.get()};
    submit.completionFence = fence.get();
    SP_CHECK(queue->Submit(submit));
    set.reset();
    view.reset();
    buffer.reset();
    SP_CHECK(fixture.descriptorApi.frees == 0);
    SP_CHECK(!command->Reset());
    SP_CHECK(fence->Wait(100) == FenceWaitStatus::Success);
    SP_CHECK(command->Reset());
    SP_CHECK(fixture.descriptorApi.frees == 1);
    SP_CHECK(fixture.bufferApi.events_.back() == "FreeMemory");
}

SP_TEST(destroying_a_pending_binding_command_waits_before_reclaiming_resources) {
    Fixture fixture;
    auto device = fixture.Device();
    auto layout = device->CreateBindingLayout({{ConstantSlot(1)}}).Value();
    auto buffer = device->CreateBuffer({256, BufferUsage::Constant}).Value();
    auto view = device->CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64}).Value();
    auto set = device->CreateResourceBindingSet({layout.get(), {{3, 0, view.get(), nullptr}}}).Value();
    auto pipeline = Pipeline(*device, *layout);
    auto command = device->CreateCommandList().Value();
    auto queue = device->CreateGraphicsQueue().Value();
    auto fence = device->CreateFence().Value();
    SP_CHECK(command->Begin());
    SP_CHECK(command->BindPipeline(pipeline.get()));
    SP_CHECK(command->BindResourceSet(0, *set, {0}));
    SP_CHECK(command->End());
    QueueSubmitDesc submit;
    submit.commandLists = {command.get()};
    submit.completionFence = fence.get();
    SP_CHECK(queue->Submit(submit));
    set.reset();
    command.reset();
    SP_CHECK(fixture.deviceApi.events_ == std::vector<std::string>{"WaitIdle"});
    SP_CHECK(fixture.descriptorApi.frees == 1);
    SP_CHECK(fence->Wait(100) == FenceWaitStatus::Success);
}

SP_TEST(fake_fence_retains_binding_resources_after_command_wrapper_is_destroyed) {
    sparrow::test::FakeDevice device;
    auto layout = device.CreateBindingLayout({{ConstantSlot(1)}}).Value();
    auto buffer = device.CreateBuffer({256, BufferUsage::Constant}).Value();
    const std::weak_ptr<const std::vector<std::byte>> backing =
        static_cast<const sparrow::test::FakeBuffer&>(*buffer).RetainStorage();
    auto view = device.CreateResourceView(*buffer, {ResourceViewType::ConstantBuffer, 0, 64}).Value();
    auto set = device.CreateResourceBindingSet({layout.get(), {{3, 0, view.get(), nullptr}}}).Value();
    auto pipeline = Pipeline(device, *layout);
    auto command = device.CreateCommandList().Value();
    auto queue = device.CreateGraphicsQueue().Value();
    auto fence = device.CreateFence().Value();
    SP_CHECK(command->Begin());
    SP_CHECK(command->BindPipeline(pipeline.get()));
    SP_CHECK(command->BindResourceSet(0, *set, {0}));
    SP_CHECK(command->End());
    QueueSubmitDesc submit;
    submit.commandLists = {command.get()};
    submit.completionFence = fence.get();
    SP_CHECK(queue->Submit(submit));
    set.reset();
    view.reset();
    buffer.reset();
    command.reset();
    SP_CHECK(!backing.expired());
    static_cast<sparrow::test::FakeFence&>(*fence).Signal();
    SP_CHECK(fence->Wait(100) == FenceWaitStatus::Success);
    SP_CHECK(backing.expired());
}
