#include "VulkanBackend.h"
#include "VulkanInstanceApi.h"

#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <cstdlib>

int main() {
    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{320, 240}, "vulkan-surface-smoke", false});
    if (!window) {
        return 2;
    }

    sparrow::vulkan::RealVulkanInstanceApi api;
    sparrow::rhi::BackendCreateDesc desc;
    desc.backend = sparrow::rhi::GraphicsBackend::Vulkan;
#ifdef NDEBUG
    desc.enableValidation = false;
#else
    desc.enableValidation = true;
#endif

    auto backend = sparrow::vulkan::VulkanBackend::Create(api, desc);
    if (!backend) {
        return 2;
    }

    auto surface = backend.Value()->CreateSurface(window.Value()->NativeHandle());
    if (!surface) {
        return 2;
    }

    if (backend.Value()->Diagnostics().ErrorCount() != 0) {
        return 3;
    }

    return 0;
}
