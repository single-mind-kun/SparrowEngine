#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/RHI/Backend.h>
#include <Sparrow/RHI/Capabilities.h>

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sparrow::test {

enum class FakeOperation {
    CreateDevice,
};

using FakeEvent = std::string;

struct FakeBackendConfig {
    std::string adapterName = "Fake GPU";
    bool dynamicRendering = true;
};

// CPU-only Fake 后端：记录对象生命周期事件，支持按操作注入故障。
class FakeBackend : public sparrow::rhi::IBackend {
public:
    explicit FakeBackend(FakeBackendConfig config = {});
    ~FakeBackend() override = default;

    std::vector<sparrow::rhi::AdapterInfo> EnumerateAdapters() override;
    sparrow::Result<std::unique_ptr<sparrow::rhi::IDevice>> CreateDevice(sparrow::rhi::AdapterId adapter) override;
    sparrow::Result<void> CreateSurface(const sparrow::platform::NativeWindowHandle&) override { return sparrow::Error{sparrow::ErrorCode::Unsupported, "fake surface"}.WithContext("FakeBackend::CreateSurface"); }
    sparrow::Result<sparrow::rhi::ISwapchain*> CreateSwapchain(const sparrow::rhi::SwapchainDesc&) override { return sparrow::Error{sparrow::ErrorCode::Unsupported, "fake swapchain"}.WithContext("FakeBackend::CreateSwapchain"); }
    std::uint64_t DiagnosticsErrorCount() const override { return 0; }
    void ReleaseSwapchain() override {}

    sparrow::rhi::AdapterId DefaultAdapter() const { return defaultAdapterId_; }
    const std::vector<FakeEvent>& Events() const { return events_; }
    std::size_t LiveObjectCount() const { return liveCount_; }

    void FailNext(FakeOperation op, sparrow::ErrorCode code) { nextFailures_[op] = code; }

    // 供 FakeDevice 在构造/析构时回调。
    void RecordEvent(FakeEvent event) { events_.push_back(std::move(event)); }
    void OnObjectCreated() { ++liveCount_; }
    void OnObjectDestroyed() { --liveCount_; }

    std::optional<sparrow::ErrorCode> ConsumeFailure(FakeOperation op) {
        auto it = nextFailures_.find(op);
        if (it == nextFailures_.end()) {
            return std::nullopt;
        }
        const auto code = it->second;
        nextFailures_.erase(it);
        return code;
    }

private:
    FakeBackendConfig config_;
    sparrow::rhi::AdapterId defaultAdapterId_ = 1;
    std::vector<FakeEvent> events_;
    std::size_t liveCount_ = 0;
    std::map<FakeOperation, sparrow::ErrorCode> nextFailures_;
};

// 供 BackendRegistry 使用的工厂入口。
sparrow::Result<std::unique_ptr<sparrow::rhi::IBackend>> CreateFakeBackend(const sparrow::rhi::BackendCreateDesc& desc);

}  // namespace sparrow::test
