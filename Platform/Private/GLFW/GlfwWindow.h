#pragma once

#include <Sparrow/Platform/IWindow.h>

#include "GlfwApi.h"
#include "GlfwRuntime.h"

#include <deque>

namespace sparrow::platform {

// GLFW_NO_API 窗口，实现 Platform 窗口契约。GLFW 类型仅存在于 Private。
class GlfwWindow : public IWindow {
public:
    GlfwWindow(const GlfwWindow&) = delete;
    GlfwWindow& operator=(const GlfwWindow&) = delete;

    static sparrow::Result<std::unique_ptr<GlfwWindow>> Create(IGlfwApi& api, const WindowDesc& desc);

    ~GlfwWindow() override;

    void PollEvents() override;
    bool ShouldClose() const override;
    void RequestClose() override;
    Extent ClientExtent() const override;
    Extent FramebufferExtent() const override;
    NativeWindowHandle NativeHandle() const override;
    std::vector<PlatformEvent> DrainEvents() override;

private:
    GlfwWindow(IGlfwApi& api, GLFWwindow* window, WindowDesc desc, GlfwRuntime::Token runtimeToken);

    static void StaticFramebufferSizeCallback(GLFWwindow* window, int width, int height);
    static void StaticWindowSizeCallback(GLFWwindow* window, int width, int height);
    static void StaticCloseCallback(GLFWwindow* window);

    void OnFramebufferSize(int width, int height);
    void OnWindowSize(int width, int height);
    void OnClose();

    IGlfwApi& api_;
    GLFWwindow* window_ = nullptr;
    WindowDesc desc_;
    Extent framebufferExtent_;
    bool closeRequested_ = false;
    std::deque<PlatformEvent> events_;
    GlfwRuntime::Token runtimeToken_;
};

}  // namespace sparrow::platform
