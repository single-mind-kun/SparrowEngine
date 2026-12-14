#include "FakeWindow.h"

#include <utility>

namespace sparrow::test {

FakeWindow::FakeWindow(sparrow::platform::WindowDesc desc)
    : desc_(std::move(desc)), framebufferExtent_(desc_.clientExtent) {}

void FakeWindow::PollEvents() {
    ++pollCount_;
}

bool FakeWindow::ShouldClose() const {
    return closeRequested_;
}

void FakeWindow::RequestClose() {
    closeRequested_ = true;
}

sparrow::platform::Extent FakeWindow::ClientExtent() const {
    return desc_.clientExtent;
}

sparrow::platform::Extent FakeWindow::FramebufferExtent() const {
    return framebufferExtent_;
}

sparrow::platform::NativeWindowHandle FakeWindow::NativeHandle() const {
    return sparrow::platform::NativeWindowHandle{};
}

std::vector<sparrow::platform::PlatformEvent> FakeWindow::DrainEvents() {
    std::vector<sparrow::platform::PlatformEvent> drained;
    drained.reserve(events_.size());
    while (!events_.empty()) {
        drained.push_back(std::move(events_.front()));
        events_.pop_front();
    }
    return drained;
}

void FakeWindow::Inject(sparrow::platform::PlatformEvent event) {
    if (const auto* close = std::get_if<sparrow::platform::CloseEvent>(&event)) {
        (void)close;
        closeRequested_ = true;
    } else if (const auto* resize = std::get_if<sparrow::platform::WindowResizeEvent>(&event)) {
        desc_.clientExtent = resize->extent;
    } else if (const auto* fb = std::get_if<sparrow::platform::FramebufferResizeEvent>(&event)) {
        framebufferExtent_ = fb->extent;
    }
    events_.push_back(std::move(event));
}

}  // namespace sparrow::test
