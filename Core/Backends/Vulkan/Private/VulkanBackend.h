#pragma once

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Foundation/Result.h>

#include <Sparrow/Platform/NativeWindowHandle.h>
#include <Sparrow/RHI/Backend.h>

#include "DeviceSelector.h"
#include "QueuePlanner.h"
#include "VulkanBufferApi.h"
#include "VulkanCommandApi.h"
#include "VulkanDevice.h"
#include "VulkanDeviceApi.h"
#include "VulkanDiagnostics.h"
#include "VulkanInstance.h"
#include "VulkanInstanceApi.h"
#include "VulkanPipelineApi.h"
#include "VulkanSurface.h"
#include "VulkanSwapchain.h"
#include "VulkanSwapchainApi.h"

#include <memory>
#include <vector>

namespace sparrow::vulkan {

// Vulkan 后端：Instance + Validation/Surface + Device + Swapchain。
class VulkanBackend : public sparrow::rhi::IBackend {
public:
    VulkanBackend(const VulkanBackend&) = delete;
    VulkanBackend& operator=(const VulkanBackend&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanBackend>> Create(
        IVulkanInstanceApi& api,
        const sparrow::rhi::BackendCreateDesc& desc);

    ~VulkanBackend() override;

    void SetDeviceApis(IVulkanDeviceApi& device, IVulkanCommandApi& command, IVulkanBufferApi& buffer, IVulkanPipelineApi& pipeline, IVulkanSwapchainApi& swapchain);

    std::vector<sparrow::rhi::AdapterInfo> EnumerateAdapters() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IDevice>> CreateDevice(sparrow::rhi::AdapterId adapter) override;

    sparrow::Result<void> CreateSurface(const sparrow::platform::NativeWindowHandle& handle);
    sparrow::Result<sparrow::rhi::ISwapchain*> CreateSwapchain(const sparrow::rhi::SwapchainDesc& desc);
    void ReleaseSwapchain() override { swapchain_.reset(); }

    const VulkanDiagnostics& Diagnostics() const { return *diagnostics_; }
    std::uint64_t DiagnosticsErrorCount() const override { return diagnostics_ ? diagnostics_->ErrorCount() : 0; }
    VkInstance InstanceHandle() const { return instance_->Handle(); }
    VkSurfaceKHR SurfaceHandle() const { return surface_ ? surface_->Handle() : VK_NULL_HANDLE; }
    sparrow::rhi::IDevice* Device() const { return deviceRaw_; }

private:
    VulkanBackend(IVulkanInstanceApi& api);

    IVulkanInstanceApi& api_;
    IVulkanDeviceApi* deviceApi_ = nullptr;
    IVulkanCommandApi* commandApi_ = nullptr;
    IVulkanBufferApi* bufferApi_ = nullptr;
    IVulkanPipelineApi* pipelineApi_ = nullptr;
    IVulkanSwapchainApi* swapchainApi_ = nullptr;
    std::unique_ptr<VulkanInstance> instance_;
    std::unique_ptr<VulkanDiagnostics> diagnostics_;
    std::unique_ptr<VulkanSurface> surface_;
    VulkanDevice* deviceRaw_ = nullptr;
    std::unique_ptr<VulkanSwapchain> swapchain_;
    std::vector<PhysicalDeviceInfo> physicalDevices_;
    QueuePlan queuePlan_{};
};

}  // namespace sparrow::vulkan
