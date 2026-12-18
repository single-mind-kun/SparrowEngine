#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>
#include <Sparrow/RHI/BackendRegistry.h>
#include <Sparrow/Renderer/AssetReader.h>
#include <Sparrow/Renderer/Renderer.h>
#include <Sparrow/Vulkan/RegisterVulkanBackend.h>

#include "AssetRoot.h"

#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <variant>
#include <vector>

namespace {

class FileAssetReader : public sparrow::renderer::IAssetReader {
public:
    explicit FileAssetReader(std::vector<std::string> roots) : roots_(std::move(roots)) {}

    sparrow::Result<std::vector<std::byte>> Read(const char* path) override {
        std::string searched;
        for (const auto& root : roots_) {
            const auto full = sparrow::sandbox::JoinPath(root, path);
            std::ifstream file(full, std::ios::binary);
            if (!file) {
                if (!searched.empty()) {
                    searched += "; ";
                }
                searched += full;
                continue;
            }
            file.seekg(0, std::ios::end);
            const auto size = file.tellg();
            file.seekg(0, std::ios::beg);
            std::vector<std::byte> data(static_cast<std::size_t>(size));
            file.read(reinterpret_cast<char*>(data.data()), size);
            return data;
        }
        return sparrow::Error{sparrow::ErrorCode::NotFound,
            std::string("missing asset '") + path + "' (searched: " + searched + ")"};
    }

private:
    std::vector<std::string> roots_;
};

// Returns the directory containing the running executable (empty on failure).
std::string ExecutableDir() {
    char buffer[MAX_PATH];
    const DWORD len = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return {};
    }
    std::string path(buffer, len);
    const auto pos = path.find_last_of("/\\");
    if (pos == std::string::npos) {
        return {};
    }
    return path.substr(0, pos);
}

constexpr int kExitSuccess = 0;
constexpr int kExitArgument = 2;
constexpr int kExitInit = 3;
constexpr int kExitRuntime = 4;
constexpr int kExitValidation = 5;

}  // namespace

int main(int argc, char** argv) {
    std::uint64_t frameLimit = 0;
    std::string assetRoot;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--frames") {
            if (i + 1 >= argc) {
                return kExitArgument;
            }
            char* end = nullptr;
            const auto n = std::strtoull(argv[i + 1], &end, 10);
            if (end == argv[i + 1] || n == 0) {
                return kExitArgument;
            }
            frameLimit = n;
            ++i;
        } else if (std::string(argv[i]) == "--asset-root") {
            if (i + 1 >= argc) {
                return kExitArgument;
            }
            assetRoot = argv[i + 1];
            ++i;
        } else {
            return kExitArgument;
        }
    }

    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Info);

    sparrow::platform::RegisterGlfwWindowBackend();
    sparrow::rhi::BackendRegistry registry;
    sparrow::vulkan::RegisterVulkanBackend(registry);

    auto window = sparrow::platform::WindowFactory::Create({{800, 600}, "SandBox", true});
    if (!window) {
        return kExitInit;
    }

    sparrow::rhi::BackendCreateDesc backendDesc;
    backendDesc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
    backendDesc.enableValidation = true;
    auto backend = registry.Create(backendDesc);
    if (!backend) {
        return kExitInit;
    }

    if (!backend.Value()->CreateSurface(window.Value()->NativeHandle())) {
        return kExitInit;
    }

    auto adapters = backend.Value()->EnumerateAdapters();
    if (adapters.empty()) {
        return kExitInit;
    }
    auto device = backend.Value()->CreateDevice(adapters[0].id);
    if (!device) {
        return kExitInit;
    }

    sparrow::rhi::SwapchainDesc swapchainDesc;
    swapchainDesc.format = sparrow::rhi::ColorFormat::Bgra8Srgb;
    swapchainDesc.presentMode = sparrow::rhi::PresentMode::Fifo;
    swapchainDesc.extent = {800, 600};
    swapchainDesc.imageCount = 2;
    auto swapchain = backend.Value()->CreateSwapchain(swapchainDesc);
    if (!swapchain) {
        return kExitInit;
    }

    auto queue = device.Value()->CreateGraphicsQueue();
    auto presentQueue = device.Value()->CreatePresentQueue();
    if (!queue || !presentQueue) {
        backend.Value()->ReleaseSwapchain();
        return kExitInit;
    }

    auto createdRenderer = sparrow::renderer::Renderer::Create(
        swapchain.Value(), device.Value().get(), queue.Value().get(), {}, presentQueue.Value().get());
    if (!createdRenderer) {
        std::fprintf(stderr, "SandBox: %s\n", createdRenderer.ErrorValue().message.c_str());
        backend.Value()->ReleaseSwapchain();
        return kExitInit;
    }
    auto renderer = std::move(createdRenderer).Value();

    auto* backendPtr = backend.Value().get();
    renderer->SetSwapchainFactory([backendPtr](const sparrow::rhi::SwapchainDesc& desc) -> sparrow::Result<sparrow::rhi::ISwapchain*> {
        return backendPtr->CreateSwapchain(desc);
    });

    FileAssetReader assets(sparrow::sandbox::AssetRootCandidates(ExecutableDir(), assetRoot));
    auto init = renderer->InitializeMvpTriangle(assets);
    if (!init) {
        std::fprintf(stderr, "SandBox: %s\n", init.ErrorValue().message.c_str());
        renderer.reset();
        backend.Value()->ReleaseSwapchain();
        return kExitInit;
    }

    std::uint64_t renderedFrames = 0;
    while (!window.Value()->ShouldClose()) {
        window.Value()->PollEvents();
        for (auto& event : window.Value()->DrainEvents()) {
            if (auto* resize = std::get_if<sparrow::platform::FramebufferResizeEvent>(&event)) {
                renderer->OnFramebufferExtent({resize->extent.width, resize->extent.height});
            }
        }
        auto status = renderer->RenderFrame();
        if (!status) {
            renderer.reset();
            backend.Value()->ReleaseSwapchain();
            return kExitRuntime;
        }
        if (status.Value() == sparrow::renderer::FrameStatus::Rendered) {
            ++renderedFrames;
            if (frameLimit > 0 && renderedFrames >= frameLimit) {
                break;
            }
        }
    }

    renderer.reset();
    const auto errorCount = backend.Value()->DiagnosticsErrorCount();
    backend.Value()->ReleaseSwapchain();

    if (errorCount != 0) {
        return kExitValidation;
    }
    return kExitSuccess;
}
