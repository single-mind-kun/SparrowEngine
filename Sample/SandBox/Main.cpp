#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>
#include <Sparrow/RHI/BackendRegistry.h>
#include <Sparrow/Renderer/AssetReader.h>
#include <Sparrow/Renderer/Renderer.h>
#include <Sparrow/Vulkan/RegisterVulkanBackend.h>

#include <cstdlib>
#include <fstream>
#include <string>
#include <variant>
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
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Info);

    sparrow::platform::RegisterGlfwWindowBackend();
    sparrow::rhi::BackendRegistry registry;
    sparrow::vulkan::RegisterVulkanBackend(registry);

    auto window = sparrow::platform::WindowFactory::Create({{800, 600}, "SandBox", true});
    if (!window) {
        return 1;
    }

    sparrow::rhi::BackendCreateDesc backendDesc;
    backendDesc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
    backendDesc.enableValidation = true;
    auto backend = registry.Create(backendDesc);
    if (!backend) {
        return 1;
    }

    if (!backend.Value()->CreateSurface(window.Value()->NativeHandle())) {
        return 1;
    }

    auto adapters = backend.Value()->EnumerateAdapters();
    if (adapters.empty()) {
        return 1;
    }
    auto device = backend.Value()->CreateDevice(adapters[0].id);
    if (!device) {
        return 1;
    }

    sparrow::rhi::SwapchainDesc swapchainDesc;
    swapchainDesc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    swapchainDesc.presentMode = sparrow::rhi::PresentMode::Fifo;
    swapchainDesc.extent = {800, 600};
    swapchainDesc.imageCount = 2;
    auto swapchain = backend.Value()->CreateSwapchain(swapchainDesc);
    if (!swapchain) {
        return 1;
    }

    auto queue = device.Value()->CreateGraphicsQueue();
    if (!queue) {
        return 1;
    }

    sparrow::renderer::Renderer renderer(swapchain.Value(), device.Value().get(), queue.Value().get());

    auto* backendPtr = backend.Value().get();
    renderer.SetSwapchainFactory([backendPtr](const sparrow::rhi::SwapchainDesc& desc) -> sparrow::Result<sparrow::rhi::ISwapchain*> {
        return backendPtr->CreateSwapchain(desc);
    });

    FileAssetReader assets;
    if (!renderer.InitializeMvpTriangle(assets)) {
        return 1;
    }

    while (!window.Value()->ShouldClose()) {
        window.Value()->PollEvents();
        for (auto& event : window.Value()->DrainEvents()) {
            if (auto* resize = std::get_if<sparrow::platform::FramebufferResizeEvent>(&event)) {
                renderer.OnFramebufferExtent({resize->extent.width, resize->extent.height});
            }
        }
        auto status = renderer.RenderFrame();
        if (!status) {
            return 1;
        }
    }

    return 0;
}
