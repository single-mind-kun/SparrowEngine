#pragma once

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Foundation/Result.h>

#include <Sparrow/Platform/NativeWindowHandle.h>
#include <Sparrow/RHI/Backend.h>

#include "VulkanDiagnostics.h"
#include "VulkanInstance.h"
#include "VulkanInstanceApi.h"
#include "VulkanSurface.h"

#include <memory>
#include <vector>

namespace sparrow::vulkan {

// Vulkan 后端（P1.C06 范围：Instance + Validation/Surface，不创建 Device）。
class VulkanBackend : public sparrow::rhi::IBackend {
public:
    VulkanBackend(const VulkanBackend&) = delete;
    VulkanBackend& operator=(const VulkanBackend&) = delete;

    static sparrow::Result<std::unique_ptr<VulkanBackend>> Create(
        IVulkanInstanceApi& api,
        const sparrow::rhi::BackendCreateDesc& desc);

    ~VulkanBackend() override;

    std::vector<sparrow::rhi::AdapterInfo> EnumerateAdapters() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IDevice>> CreateDevice(sparrow::rhi::AdapterId adapter) override;

    sparrow::Result<void> CreateSurface(const sparrow::platform::NativeWindowHandle& handle);

    const VulkanDiagnostics& Diagnostics() const { return *diagnostics_; }
    VkInstance InstanceHandle() const { return instance_->Handle(); }
    VkSurfaceKHR SurfaceHandle() const { return surface_ ? surface_->Handle() : VK_NULL_HANDLE; }

private:
    VulkanBackend(IVulkanInstanceApi& api);

    IVulkanInstanceApi& api_;
    // 成员顺序保证逆序销毁：surface -> diagnostics(messenger) -> instance。
    std::unique_ptr<VulkanInstance> instance_;
    std::unique_ptr<VulkanDiagnostics> diagnostics_;
    std::unique_ptr<VulkanSurface> surface_;
};

}  // namespace sparrow::vulkan
