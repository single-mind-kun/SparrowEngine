#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "VulkanBackend.h"
#include "VulkanBufferApi.h"
#include "VulkanCommandApi.h"
#include "VulkanCommandList.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanInstanceApi.h"
#include "VulkanPipelineApi.h"
#include "VulkanQueue.h"
#include "VulkanSwapchain.h"
#include "VulkanSwapchainApi.h"

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>
#include <Sparrow/Renderer/Renderer.h>

#include <vulkan/vulkan.h>

#include <cstdio>
#include <cstdlib>

int main() {
    sparrow::SetLogSink([](const sparrow::LogRecord& record) { std::fprintf(stderr, "%s\n", record.message.c_str()); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);

    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{640, 480}, "vulkan-empty-frame-smoke", false});
    if (!window) {
        return 2;
    }

    sparrow::vulkan::RealVulkanInstanceApi instanceApi;
    sparrow::rhi::BackendCreateDesc backendDesc;
    backendDesc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
#ifdef NDEBUG
    backendDesc.enableValidation = false;
#else
    backendDesc.enableValidation = true;
#endif
    auto backend = sparrow::vulkan::VulkanBackend::Create(instanceApi, backendDesc);
    if (!backend) {
        return 2;
    }
    if (!backend.Value()->CreateSurface(window.Value()->NativeHandle())) {
        return 2;
    }

    sparrow::vulkan::RealVulkanDeviceApi deviceApi;
    auto candidates = deviceApi.EnumeratePhysicalDevices(backend.Value()->InstanceHandle(), backend.Value()->SurfaceHandle());
    auto selected = sparrow::vulkan::SelectDevice(candidates);
    if (!selected) {
        return 2;
    }
    auto plan = sparrow::vulkan::PlanQueues(selected.Value().queueFamilies);
    if (!plan) {
        return 2;
    }

    sparrow::vulkan::RealVulkanCommandApi commandApi;
    sparrow::vulkan::RealVulkanBufferApi bufferApi;
    sparrow::vulkan::RealVulkanPipelineApi pipelineApi;
    auto device = sparrow::vulkan::VulkanDevice::Create(backend.Value()->InstanceHandle(), deviceApi, commandApi, bufferApi, pipelineApi, selected.Value(), plan.Value());
    if (!device) {
        return 2;
    }

    sparrow::vulkan::RealVulkanSwapchainApi swapchainApi;
    sparrow::rhi::SwapchainDesc swapchainDesc;
    swapchainDesc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    swapchainDesc.presentMode = sparrow::rhi::PresentMode::Fifo;
    swapchainDesc.extent = {640, 480};
    swapchainDesc.imageCount = 2;
    auto swapchain = sparrow::vulkan::VulkanSwapchain::Create(swapchainApi, device.Value()->Handle(), backend.Value()->SurfaceHandle(), plan.Value().graphicsFamily, plan.Value().presentFamily, swapchainDesc, device.Value()->SwapchainImages());
    if (!swapchain) {
        return 2;
    }

    auto queue = device.Value()->CreateVulkanGraphicsQueue();
    sparrow::renderer::Renderer renderer(swapchain.Value().get(), device.Value().get(), queue.get());

    for (int frame = 0; frame < 3; ++frame) {
        auto begin = renderer.BeginFrame();
        if (!begin) {
            return 2;
        }
        if (begin.Value().status == sparrow::renderer::FrameStatus::NeedsRecreate) {
            return 2;
        }
        auto token = std::move(begin.Value().token).value();
        auto status = renderer.EndFrame(std::move(token), [&](sparrow::rhi::ICommandList& commandList,
            std::uint32_t imageIndex) -> sparrow::Result<void> {
            using sparrow::rhi::ResourceState;
            const auto image = swapchain.Value()->ImageResource(imageIndex);
            if (auto result = commandList.Barrier({{}, {}, {{image, image->CurrentState(), ResourceState::ColorAttachment}}}); !result) {
                return result.ErrorValue();
            }

            sparrow::rhi::RenderingTarget target;
            target.extent = {640, 480};
            target.colorView = swapchain.Value()->ImageView(imageIndex);
            if (auto result = commandList.BeginRendering(target); !result) { return result.ErrorValue(); }
            if (auto result = commandList.EndRendering(); !result) { return result.ErrorValue(); }
            return commandList.Barrier({{}, {}, {{image, ResourceState::ColorAttachment, ResourceState::Present}}});
        });
        if (!status) {
            return 2;
        }
    }

    queue->WaitIdle();

    if (backend.Value()->Diagnostics().ErrorCount() != 0) {
        return 5;
    }
    return 0;
}
