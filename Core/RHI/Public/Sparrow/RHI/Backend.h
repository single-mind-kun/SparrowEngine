#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/Platform/NativeWindowHandle.h>
#include <Sparrow/RHI/Capabilities.h>
#include <Sparrow/RHI/Device.h>
#include <Sparrow/RHI/Swapchain.h>

#include <memory>
#include <vector>

namespace sparrow::rhi {

class ISwapchain;

// 图形后端接口：不可复制，公共头不包含任何具体 SDK 类型。
class IBackend {
public:
    IBackend(const IBackend&) = delete;
    IBackend& operator=(const IBackend&) = delete;

    virtual ~IBackend() = default;

    virtual std::vector<AdapterInfo> EnumerateAdapters() = 0;
    virtual sparrow::Result<std::unique_ptr<IDevice>> CreateDevice(AdapterId adapter) = 0;
    virtual sparrow::Result<void> CreateSurface(const sparrow::platform::NativeWindowHandle& handle) = 0;
    virtual sparrow::Result<ISwapchain*> CreateSwapchain(const SwapchainDesc& desc) = 0;
    virtual std::uint64_t DiagnosticsErrorCount() const = 0;
    virtual void ReleaseSwapchain() = 0;

protected:
    IBackend() = default;
};

}  // namespace sparrow::rhi
