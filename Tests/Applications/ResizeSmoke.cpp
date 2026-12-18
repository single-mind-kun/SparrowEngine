#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "VulkanBackend.h"
#include "VulkanBufferApi.h"
#include "VulkanCommandApi.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanInstanceApi.h"
#include "VulkanPipelineApi.h"
#include "VulkanSwapchainApi.h"

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>
#include <Sparrow/Renderer/AssetReader.h>
#include <Sparrow/Renderer/Renderer.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

class FileAssetReader : public sparrow::renderer::IAssetReader {
public:
    sparrow::Result<std::vector<std::byte>> Read(const char* path) override {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            return sparrow::Error{sparrow::ErrorCode::NotFound, std::string("missing asset: ") + path};
        }
        file.seekg(0, std::ios::end);
        const auto size = file.tellg();
        file.seekg(0, std::ios::beg);
        std::vector<std::byte> data(static_cast<std::size_t>(size));
        file.read(reinterpret_cast<char*>(data.data()), size);
        return data;
    }
};

}  // namespace

int main() {
    sparrow::SetLogSink([](const sparrow::LogRecord& record) { std::fprintf(stderr, "%s\n", record.message.c_str()); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);

    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{800, 600}, "resize-smoke", false});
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
    sparrow::vulkan::RealVulkanCommandApi commandApi;
    sparrow::vulkan::RealVulkanBufferApi bufferApi;
    sparrow::vulkan::RealVulkanPipelineApi pipelineApi;
    sparrow::vulkan::RealVulkanSwapchainApi swapchainApi;
    backend.Value()->SetDeviceApis(deviceApi, commandApi, bufferApi, pipelineApi, swapchainApi);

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

    sparrow::rhi::SwapchainDesc swapchainDesc;
    swapchainDesc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    swapchainDesc.presentMode = sparrow::rhi::PresentMode::Fifo;
    swapchainDesc.extent = {800, 600};
    swapchainDesc.imageCount = 2;
    auto swapchain = sparrow::vulkan::VulkanSwapchain::Create(swapchainApi, device.Value()->Handle(), backend.Value()->SurfaceHandle(), plan.Value().graphicsFamily, plan.Value().presentFamily, swapchainDesc, device.Value()->SwapchainImages());
    if (!swapchain) {
        return 2;
    }
    std::unique_ptr<sparrow::vulkan::VulkanSwapchain> swapchainOwner = std::move(swapchain).Value();

    auto queue = device.Value()->CreateGraphicsQueue();
    if (!queue) {
        return 2;
    }

    sparrow::renderer::Renderer renderer(swapchainOwner.get(), device.Value().get(), queue.Value().get());
    renderer.SetSwapchainFactory([&](const sparrow::rhi::SwapchainDesc& desc) -> sparrow::Result<sparrow::rhi::ISwapchain*> {
        swapchainOwner.reset();
        auto newSwapchain = sparrow::vulkan::VulkanSwapchain::Create(swapchainApi, device.Value()->Handle(), backend.Value()->SurfaceHandle(), plan.Value().graphicsFamily, plan.Value().presentFamily, desc, device.Value()->SwapchainImages());
        if (!newSwapchain) {
            return newSwapchain.ErrorValue();
        }
        swapchainOwner = std::move(newSwapchain).Value();
        return swapchainOwner.get();
    });

    FileAssetReader assets;
    if (!renderer.InitializeMvpTriangle(assets)) {
        return 2;
    }

    auto renderFrames = [&](int count) -> bool {
        for (int i = 0; i < count; ++i) {
            auto status = renderer.RenderFrame();
            if (!status) {
                std::fprintf(stderr, "RenderFrame error: %s\n", status.ErrorValue().message.c_str());
                return false;
            }
        }
        return true;
    };

    if (!renderFrames(3)) {
        return 2;
    }

    renderer.OnFramebufferExtent({800, 600});
    if (!renderFrames(3)) {
        return 2;
    }

    renderer.OnFramebufferExtent({0, 0});
    auto paused = renderer.RenderFrame();
    if (!paused || paused.Value() != sparrow::renderer::FrameStatus::Paused) {
        return 2;
    }

    renderer.OnFramebufferExtent({800, 600});
    if (!renderFrames(3)) {
        return 2;
    }

    queue.Value()->WaitIdle();

    const auto errorCount = backend.Value()->Diagnostics().ErrorCount();
    backend.Value()->ReleaseSwapchain();
    if (errorCount != 0) {
        return 5;
    }
    return 0;
}
