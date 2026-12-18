#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "VulkanBackend.h"
#include "VulkanBufferApi.h"
#include "VulkanCommandApi.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanInstanceApi.h"

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <array>
#include <cstdio>
#include <cstdlib>

int main() {
    sparrow::SetLogSink([](const sparrow::LogRecord& record) { std::fprintf(stderr, "%s\n", record.message.c_str()); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);

    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{640, 480}, "vulkan-buffer-smoke", false});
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

    sparrow::rhi::BufferDesc desc;
    desc.size = 60;
    desc.usage = sparrow::rhi::BufferUsage::Vertex;
    desc.access = sparrow::rhi::MemoryAccess::CpuToGpu;
    auto buffer = device.Value()->CreateBuffer(desc);
    if (!buffer) {
        return 2;
    }
    std::byte data[12]{};
    if (!buffer.Value()->Upload(13, data, 12)) {
        return 2;
    }

    desc.usage = sparrow::rhi::BufferUsage::CopyDst;
    desc.access = sparrow::rhi::MemoryAccess::GpuOnly;
    auto gpuOnly = device.Value()->CreateBuffer(desc);
    if (!gpuOnly) {
        return 2;
    }
    const auto upload = gpuOnly.Value()->Upload(0, data, 12);
    if (upload || upload.ErrorValue().code != sparrow::ErrorCode::Unsupported) {
        return 2;
    }

    using namespace sparrow::rhi;
    auto transfers = device.Value()->CreateUploadQueue();
    auto texture = device.Value()->CreateTexture({TextureDimension::Texture2D, TextureFormat::Rgba8Unorm,
        TextureUsage::CopyDst | TextureUsage::Sampled, {4, 2, 1}});
    TextureUploadRegion region{};
    region.extent = {4, 2, 1};
    region.rowPitch = 24;
    const std::array<std::byte, 40> pixels{};
    if (!transfers || !texture || !transfers.Value()->EnqueueBuffer(*gpuOnly.Value(), 4, data, 12) ||
        !transfers.Value()->EnqueueTexture(*texture.Value(), region, pixels.data(), pixels.size())) {
        return 2;
    }
    auto ticket = transfers.Value()->Submit();
    auto graphics = device.Value()->CreateGraphicsQueue();
    if (!ticket || !graphics || !graphics.Value()->WaitIdle()) {
        return 2;
    }
    auto done = transfers.Value()->Poll(ticket.Value());
    if (!done || !done.Value()) {
        return 2;
    }
    device.Value().reset();

    if (backend.Value()->Diagnostics().ErrorCount() != 0) {
        return 5;
    }
    return 0;
}
