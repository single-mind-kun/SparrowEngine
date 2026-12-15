#include "FakeBackend.h"

#include "FakeDevice.h"

namespace sparrow::test {

FakeBackend::FakeBackend(FakeBackendConfig config) : config_(std::move(config)) {}

std::vector<sparrow::rhi::AdapterInfo> FakeBackend::EnumerateAdapters() {
    sparrow::rhi::AdapterInfo info;
    info.id = defaultAdapterId_;
    info.name = config_.adapterName;
    info.backend = sparrow::rhi::GraphicsBackend::Fake;
    info.deviceType = sparrow::rhi::DeviceType::Cpu;
    info.capabilities.dynamicRendering = config_.dynamicRendering;
    info.capabilities.swapchain = false;
    return {info};
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IDevice>> FakeBackend::CreateDevice(sparrow::rhi::AdapterId adapter) {
    if (const auto failure = ConsumeFailure(FakeOperation::CreateDevice)) {
        return sparrow::Error{*failure, "injected failure"}.WithContext("FakeBackend::CreateDevice");
    }
    if (adapter != defaultAdapterId_) {
        return sparrow::Error{sparrow::ErrorCode::NotFound, "unknown adapter"}.WithContext("FakeBackend::CreateDevice");
    }
    RecordEvent("CreateDevice");
    OnObjectCreated();
    return std::unique_ptr<sparrow::rhi::IDevice>(new FakeDevice(*this));
}

sparrow::Result<std::unique_ptr<sparrow::rhi::IBackend>> CreateFakeBackend(const sparrow::rhi::BackendCreateDesc& desc) {
    (void)desc;
    return std::unique_ptr<sparrow::rhi::IBackend>(new FakeBackend());
}

}  // namespace sparrow::test
