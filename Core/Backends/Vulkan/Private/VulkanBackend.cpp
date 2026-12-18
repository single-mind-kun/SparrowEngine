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

void VulkanBackend::SetDeviceApis(IVulkanDeviceApi& device, IVulkanCommandApi& command, IVulkanBufferApi& buffer, IVulkanPipelineApi& pipeline, IVulkanSwapchainApi& swapchain) {
    deviceApi_ = &device;
    commandApi_ = &command;
    bufferApi_ = &buffer;
    pipelineApi_ = &pipeline;
    swapchainApi_ = &swapchain;
}

std::vector<sparrow::rhi::AdapterInfo> VulkanBackend::EnumerateAdapters() {
    if (deviceApi_ == nullptr) {
        return {};
    }
    physicalDevices_ = deviceApi_->EnumeratePhysicalDevices(instance_->Handle(), SurfaceHandle());
    std::vector<sparrow::rhi::AdapterInfo> adapters;
    adapters.reserve(physicalDevices_.size());
    for (const auto& info : physicalDevices_) {
        sparrow::rhi::AdapterInfo adapter;
        adapter.id = info.stableId;
        adapter.name = info.name;
        adapter.backend = sparrow::rhi::GraphicsBackend::Vulkan;
        adapter.deviceType = info.type;
        adapter.capabilities.dynamicRendering = info.dynamicRendering;
        adapter.capabilities.synchronization2 = info.synchronization2;
        adapter.capabilities.swapchain = true;
        adapters.push_back(adapter);
    }
    return adapters;
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IDevice>> VulkanBackend::CreateDevice(sparrow::rhi::AdapterId adapter) {
    if (deviceApi_ == nullptr || commandApi_ == nullptr || bufferApi_ == nullptr || pipelineApi_ == nullptr) {
        return sparrow::Error{sparrow::ErrorCode::Unsupported, "device APIs not configured"}.WithContext("VulkanBackend::CreateDevice");
    }
    const PhysicalDeviceInfo* selected = nullptr;
    for (const auto& info : physicalDevices_) {
        if (info.stableId == adapter) {
            selected = &info;
            break;
        }
    }
    if (selected == nullptr) {
        return sparrow::Error{sparrow::ErrorCode::NotFound, "adapter not found"}.WithContext("VulkanBackend::CreateDevice");
    }
    auto plan = PlanQueues(selected->queueFamilies);
    if (!plan) {
        return plan.ErrorValue();
    }
    queuePlan_ = plan.Value();
    auto device = VulkanDevice::Create(InstanceHandle(), *deviceApi_, *commandApi_, *bufferApi_, *pipelineApi_, *selected, queuePlan_);
    if (!device) {
        return device.ErrorValue();
    }
    deviceRaw_ = device.Value().get();
    return std::unique_ptr<sparrow::rhi::IDevice>(device.Value().release());
}

sparrow::Result<sparrow::rhi::ISwapchain*> VulkanBackend::CreateSwapchain(const sparrow::rhi::SwapchainDesc& desc) {
    if (deviceRaw_ == nullptr || swapchainApi_ == nullptr || surface_ == nullptr) {
        return sparrow::Error{sparrow::ErrorCode::InvalidState, "device or surface not ready"}.WithContext("VulkanBackend::CreateSwapchain");
    }
    swapchain_.reset();
    auto swapchain = VulkanSwapchain::Create(*swapchainApi_, deviceRaw_->Handle(), SurfaceHandle(),
        queuePlan_.graphicsFamily, queuePlan_.presentFamily, desc, deviceRaw_->SwapchainImages());
    if (!swapchain) {
        return swapchain.ErrorValue();
    }
    swapchain_ = std::move(swapchain).Value();
    return swapchain_.get();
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
