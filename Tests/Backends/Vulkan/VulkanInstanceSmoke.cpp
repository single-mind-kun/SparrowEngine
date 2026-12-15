#include "VulkanBackend.h"
#include "VulkanInstanceApi.h"

#include <cstdlib>

int main() {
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
    return 0;
}
