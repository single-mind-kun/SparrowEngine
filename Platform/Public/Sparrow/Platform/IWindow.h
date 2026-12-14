#pragma once

#include <Sparrow/Platform/NativeWindowHandle.h>
#include <Sparrow/Platform/WindowTypes.h>

#include <vector>

namespace sparrow::platform {

// 后端无关的窗口接口。所有权唯一（不可拷贝），公共头不暴露窗口/图形后端类型。
class IWindow {
public:
    IWindow(const IWindow&) = delete;
    IWindow& operator=(const IWindow&) = delete;

    virtual ~IWindow() = default;

    virtual void PollEvents() = 0;
    virtual bool ShouldClose() const = 0;
    virtual void RequestClose() = 0;
    virtual Extent ClientExtent() const = 0;
    virtual Extent FramebufferExtent() const = 0;
    virtual NativeWindowHandle NativeHandle() const = 0;
    virtual std::vector<PlatformEvent> DrainEvents() = 0;

protected:
    IWindow() = default;
};

}  // namespace sparrow::platform
