#include <Sparrow/RHI/BackendRegistry.h>
#include <Sparrow/Vulkan/RegisterVulkanBackend.h>

#include "VulkanBackend.h"
#include "VulkanInstanceApi.h"

#include <memory>

namespace sparrow::vulkan {
namespace {

RealVulkanInstanceApi& Api() {
    static RealVulkanInstanceApi api;
    return api;
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IBackend>> CreateVulkanBackend(const sparrow::rhi::BackendCreateDesc& desc) {
    auto backend = VulkanBackend::Create(Api(), desc);
    if (!backend) {
        return backend.ErrorValue();
    }
    return std::unique_ptr<sparrow::rhi::IBackend>(std::move(backend).Value());
}

}  // namespace

void RegisterVulkanBackend(sparrow::rhi::BackendRegistry& registry) {
    registry.Register(sparrow::rhi::GraphicsBackend::Vulkan, &CreateVulkanBackend);
}

}  // namespace sparrow::vulkan
