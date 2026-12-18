#include "DeviceSelector.h"
#include "VulkanBackend.h"
#include "VulkanTexture.h"

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>
#include <Sparrow/RHI/Synchronization.h>

#include <array>
#include <cstdio>
#include <limits>

namespace {

using namespace sparrow::rhi;
using namespace sparrow::vulkan;

constexpr std::array<float, 4> clearColor = {0.25f, 0.5f, 0.75f, 1.0f};
constexpr float clearDepth = 0.5f;

class RecordingCommandApi final : public RealVulkanCommandApi {
public:
    void CmdBeginRendering(VkCommandBuffer buffer, const VkRenderingInfo* info) override {
        if (info->colorAttachmentCount == 1 && info->pDepthAttachment != nullptr) {
            const auto& color = info->pColorAttachments[0];
            const auto& depth = *info->pDepthAttachment;
            observedClear = color.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR &&
                color.storeOp == VK_ATTACHMENT_STORE_OP_STORE &&
                depth.loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR &&
                depth.storeOp == VK_ATTACHMENT_STORE_OP_DONT_CARE &&
                depth.clearValue.depthStencil.depth == clearDepth;
            for (std::size_t i = 0; i < clearColor.size(); ++i) {
                observedClear = observedClear && color.clearValue.color.float32[i] == clearColor[i];
            }
        }
        RealVulkanCommandApi::CmdBeginRendering(buffer, info);
    }

    bool observedClear = false;
};

sparrow::Result<void> RenderOffscreen(VulkanDevice& device) {
    constexpr Extent3D extent{32, 16, 1};
    auto color = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::Rgba8Unorm, TextureUsage::ColorAttachment, extent
    });
    auto depth = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::D32Float, TextureUsage::DepthAttachment, extent
    });
    if (!color) { return color.ErrorValue(); }
    if (!depth) { return depth.ErrorValue(); }
    auto colorView = device.CreateTextureView(*color.Value(), {});
    auto depthView = device.CreateTextureView(*depth.Value(), {TextureAspect::Depth});
    if (!colorView) { return colorView.ErrorValue(); }
    if (!depthView) { return depthView.ErrorValue(); }
    auto command = device.CreateCommandList();
    auto fence = device.CreateFence();
    if (!command) { return command.ErrorValue(); }
    if (!fence) { return fence.ErrorValue(); }
    auto queue = device.CreateVulkanGraphicsQueue();

    if (auto result = command.Value()->Begin(); !result) { return result.ErrorValue(); }
    if (auto result = command.Value()->Barrier({{}, {
        {color.Value().get(), {}, ResourceState::Undefined, ResourceState::ColorAttachment},
        {depth.Value().get(), {}, ResourceState::Undefined, ResourceState::DepthAttachment}}, {}}); !result) {
        return result.ErrorValue();
    }

    RenderingDesc rendering;
    rendering.extent = {extent.width, extent.height};
    rendering.colors = {{colorView.Value().get(), AttachmentLoadOp::Clear, AttachmentStoreOp::Store, clearColor}};
    rendering.depth = DepthAttachmentDesc{
        depthView.Value().get(), AttachmentLoadOp::Clear, AttachmentStoreOp::Discard, clearDepth
    };
    if (auto result = command.Value()->BeginRendering(rendering); !result) { return result.ErrorValue(); }
    if (auto result = command.Value()->EndRendering(); !result) { return result.ErrorValue(); }
    if (auto result = command.Value()->End(); !result) { return result.ErrorValue(); }
    QueueSubmitDesc submit;
    submit.commandLists = {command.Value().get()};
    submit.completionFence = fence.Value().get();
    if (auto result = queue->Submit(submit); !result) { return result.ErrorValue(); }
    if (fence.Value()->Wait(std::numeric_limits<std::uint64_t>::max()) != FenceWaitStatus::Success) {
        (void)queue->WaitIdle();
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "offscreen submission did not complete"};
    }
    return {};
}

}  // namespace

int main() {
    sparrow::SetLogSink([](const sparrow::LogRecord& record) { std::fprintf(stderr, "%s\n", record.message.c_str()); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);
    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{64, 32}, "vulkan-offscreen-render-smoke", false});
    if (!window) { return 2; }

    RealVulkanInstanceApi instanceApi;
    RealVulkanDeviceApi deviceApi;
    RecordingCommandApi commandApi;
    RealVulkanBufferApi bufferApi;
    RealVulkanPipelineApi pipelineApi;
    BackendCreateDesc backendDesc;
    backendDesc.backend = GraphicsBackend::Vulkan;
#ifndef NDEBUG
    backendDesc.enableValidation = true;
#endif
    auto backend = VulkanBackend::Create(instanceApi, backendDesc);
    if (!backend || !backend.Value()->CreateSurface(window.Value()->NativeHandle())) { return 2; }
    auto selected = SelectDevice(
        deviceApi.EnumeratePhysicalDevices(backend.Value()->InstanceHandle(), backend.Value()->SurfaceHandle()));
    if (!selected) { return 2; }
    auto queues = PlanQueues(selected.Value().queueFamilies);
    if (!queues) { return 2; }
    auto device = VulkanDevice::Create(backend.Value()->InstanceHandle(), deviceApi, commandApi, bufferApi, pipelineApi, selected.Value(), queues.Value());
    if (!device) { return 2; }
    if (auto result = RenderOffscreen(*device.Value()); !result) {
        std::fprintf(stderr, "%s: %s\n", result.ErrorValue().context.c_str(), result.ErrorValue().message.c_str());
        return 3;
    }
    device.Value().reset();
    return commandApi.observedClear && backend.Value()->DiagnosticsErrorCount() == 0 ? 0 : 4;
}
