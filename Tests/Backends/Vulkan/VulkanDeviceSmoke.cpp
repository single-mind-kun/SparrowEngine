#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "VulkanBackend.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanInstanceApi.h"

#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <cstdio>
#include <cstdlib>

int main() {
    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{320, 240}, "vulkan-device-smoke", false});
    if (!window) {
        return 2;
    }

    sparrow::vulkan::RealVulkanInstanceApi instanceApi;
    sparrow::rhi::BackendCreateDesc desc;
    desc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
#ifdef NDEBUG
    desc.enableValidation = false;
#else
    desc.enableValidation = true;
#endif

    auto backend = sparrow::vulkan::VulkanBackend::Create(instanceApi, desc);
    if (!backend) {
        return 2;
    }
    auto surface = backend.Value()->CreateSurface(window.Value()->NativeHandle());
    if (!surface) {
        return 2;
    }

    sparrow::vulkan::RealVulkanDeviceApi deviceApi;
    sparrow::vulkan::RealVulkanCommandApi commandApi;
    sparrow::vulkan::RealVulkanBufferApi bufferApi;
    sparrow::vulkan::RealVulkanPipelineApi pipelineApi;
    auto candidates = deviceApi.EnumeratePhysicalDevices(backend.Value()->InstanceHandle(), backend.Value()->SurfaceHandle());
    auto selected = sparrow::vulkan::SelectDevice(candidates);
    if (!selected) {
        return 2;
    }

    auto plan = sparrow::vulkan::PlanQueues(selected.Value().queueFamilies);
    if (!plan) {
        return 2;
    }

    auto device = sparrow::vulkan::VulkanDevice::Create(backend.Value()->InstanceHandle(), deviceApi, commandApi, bufferApi, pipelineApi, selected.Value(), plan.Value());
    if (!device) {
        return 2;
    }

    std::printf("Selected device: %s\n", selected.Value().name.c_str());

    auto graphicsQueue = device.Value()->CreateVulkanGraphicsQueue();
    auto presentQueue = device.Value()->CreateVulkanPresentQueue();

    if (backend.Value()->Diagnostics().ErrorCount() != 0) {
        return 4;
    }

    return 0;
}
