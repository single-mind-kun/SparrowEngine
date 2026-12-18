#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "VulkanBackend.h"
#include "VulkanCommandApi.h"
#include "VulkanCommandList.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanInstanceApi.h"
#include "VulkanQueue.h"
#include "VulkanSynchronization.h"

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <cstdio>
#include <cstdlib>

int main() {
    sparrow::SetLogSink([](const sparrow::LogRecord& record) { std::fprintf(stderr, "%s\n", record.message.c_str()); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);

    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{640, 480}, "vulkan-command-smoke", false});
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

    auto commandList = device.Value()->CreateCommandList().Value();
    commandList->Reset();
    commandList->Begin();
    commandList->End();

    auto queue = device.Value()->CreateVulkanGraphicsQueue();
    auto fence = device.Value()->CreateFence().Value();

    sparrow::rhi::QueueSubmitDesc desc;
    desc.commandLists = {commandList.get()};
    desc.completionFence = fence.get();
    if (!queue->Submit(desc)) {
        return 2;
    }

    if (fence->Wait(5000000000ULL) != sparrow::rhi::FenceWaitStatus::Success) {
        return 3;
    }

    queue->WaitIdle();

    if (backend.Value()->Diagnostics().ErrorCount() != 0) {
        return 5;
    }

    return 0;
}
