#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/RHI/Device.h>
#include <Sparrow/RHI/Handle.h>

namespace sparrow::test {

class FakeBackend;

// CPU-only Fake 设备：可选关联 FakeBackend 以记录生命周期事件。
class FakeDevice : public sparrow::rhi::IDevice {
public:
    FakeDevice() = default;
    explicit FakeDevice(FakeBackend& backend);
    ~FakeDevice() override;

    template <typename Tag>
    sparrow::Result<void> Validate(const sparrow::rhi::Handle<Tag>& handle) {
        if (!handle.IsValid()) {
            return sparrow::Error{sparrow::ErrorCode::InvalidHandle, "handle is invalid"}.WithContext("FakeDevice::Validate");
        }
        return {};
    }

private:
    FakeBackend* backend_ = nullptr;
};

}  // namespace sparrow::test
