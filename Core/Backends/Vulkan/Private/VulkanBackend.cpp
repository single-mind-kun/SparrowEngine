#include "VulkanBackend.h"

#include <string>
#include <utility>

namespace sparrow::vulkan {
namespace {

constexpr const char* kRequiredExtensions[] = {
    VK_KHR_SURFACE_EXTENSION_NAME,
    VK_KHR_WIN32_SURFACE_EXTENSION_NAME,
    VK_EXT_DEBUG_UTILS_EXTENSION_NAME,
};

// 验证消息转发到 Foundation 全局日志。
sparrow::LogSink ForwardingSink() {
    return [](const sparrow::LogRecord& record) { sparrow::WriteLog(record); };
}

}  // namespace

sparrow::Result<std::unique_ptr<VulkanBackend>> VulkanBackend::Create(
    IVulkanInstanceApi& api,
    const sparrow::rhi::BackendCreateDesc& desc) {
    auto backend = std::unique_ptr<VulkanBackend>(new VulkanBackend(api));

    std::vector<const char*> requiredExtensions(std::begin(kRequiredExtensions), std::end(kRequiredExtensions));

    auto instance = VulkanInstance::Create(api, requiredExtensions, desc.enableValidation);
    if (!instance) {
        return instance.ErrorValue();
    }
    backend->instance_ = std::move(instance).Value();

    if (desc.enableValidation) {
        auto diagnostics = VulkanDiagnostics::Create(api, backend->instance_->Handle(), ForwardingSink());
        if (!diagnostics) {
            return diagnostics.ErrorValue();
        }
        backend->diagnostics_ = std::move(diagnostics).Value();
    } else {
        backend->diagnostics_ = std::unique_ptr<VulkanDiagnostics>(new VulkanDiagnostics(ForwardingSink()));
    }

    return backend;
}

VulkanBackend::VulkanBackend(IVulkanInstanceApi& api) : api_(api) {}

VulkanBackend::~VulkanBackend() = default;

std::vector<sparrow::rhi::AdapterInfo> VulkanBackend::EnumerateAdapters() {
    return {};
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IDevice>> VulkanBackend::CreateDevice(sparrow::rhi::AdapterId /*adapter*/) {
    return sparrow::Error{sparrow::ErrorCode::Unsupported, "device creation is not implemented in P1.C06"}.WithContext("VulkanBackend::CreateDevice");
}

sparrow::Result<void> VulkanBackend::CreateSurface(const sparrow::platform::NativeWindowHandle& handle) {
    auto surface = VulkanSurface::Create(api_, instance_->Handle(), handle);
    if (!surface) {
        return surface.ErrorValue();
    }
    surface_ = std::move(surface).Value();
    return {};
}

}  // namespace sparrow::vulkan
