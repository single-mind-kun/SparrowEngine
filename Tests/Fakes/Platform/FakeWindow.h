#pragma once

#include <Sparrow/Platform/IWindow.h>

#include <deque>

namespace sparrow::test {

// CPU-only Fake Window：可注入事件并记录调用，用于 RHI/Renderer 的无 GPU 测试。
class FakeWindow : public sparrow::platform::IWindow {
public:
    explicit FakeWindow(sparrow::platform::WindowDesc desc);

    void PollEvents() override;
    bool ShouldClose() const override;
    void RequestClose() override;
    sparrow::platform::Extent ClientExtent() const override;
    sparrow::platform::Extent FramebufferExtent() const override;
    sparrow::platform::NativeWindowHandle NativeHandle() const override;
    std::vector<sparrow::platform::PlatformEvent> DrainEvents() override;

    // 测试专用：注入事件，入队时同步对应缓存。
    void Inject(sparrow::platform::PlatformEvent event);

    std::size_t PollCount() const { return pollCount_; }

private:
    sparrow::platform::WindowDesc desc_;
    sparrow::platform::Extent framebufferExtent_;
    bool closeRequested_ = false;
    std::size_t pollCount_ = 0;
    std::deque<sparrow::platform::PlatformEvent> events_;
};

}  // namespace sparrow::test
