#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/RHI/Capabilities.h>
#include <Sparrow/RHI/Device.h>

#include <memory>
#include <vector>

namespace sparrow::rhi {

// 图形后端接口：不可复制，公共头不包含任何具体 SDK 类型。
class IBackend {
public:
    IBackend(const IBackend&) = delete;
    IBackend& operator=(const IBackend&) = delete;

    virtual ~IBackend() = default;

    virtual std::vector<AdapterInfo> EnumerateAdapters() = 0;
    virtual sparrow::Result<std::unique_ptr<IDevice>> CreateDevice(AdapterId adapter) = 0;

protected:
    IBackend() = default;
};

}  // namespace sparrow::rhi
