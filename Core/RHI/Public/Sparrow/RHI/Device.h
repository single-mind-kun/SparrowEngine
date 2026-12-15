#pragma once

namespace sparrow::rhi {

// 逻辑设备接口：不可复制，公共头不包含任何具体 SDK 类型。
class IDevice {
public:
    IDevice(const IDevice&) = delete;
    IDevice& operator=(const IDevice&) = delete;

    virtual ~IDevice() = default;

protected:
    IDevice() = default;
};

}  // namespace sparrow::rhi
