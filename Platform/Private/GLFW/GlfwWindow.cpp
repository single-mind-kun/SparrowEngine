#include "GlfwWindow.h"

#include <unordered_map>
#include <utility>

namespace sparrow::platform {
namespace {

// GLFWwindow* -> GlfwWindow* 注册表，供静态回调取回实现对象。
std::unordered_map<GLFWwindow*, GlfwWindow*>& WindowRegistry() {
    static std::unordered_map<GLFWwindow*, GlfwWindow*> registry;
    return registry;
}

}  // namespace

sparrow::Result<std::unique_ptr<GlfwWindow>> GlfwWindow::Create(IGlfwApi& api, const WindowDesc& desc) {
    auto token = GlfwRuntime::Acquire(api);
    if (!token) {
        return token.ErrorValue();
    }

    api.WindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    api.WindowHint(GLFW_RESIZABLE, desc.resizable ? GLFW_TRUE : GLFW_FALSE);

    GLFWwindow* window = api.CreateGLFWWindow(static_cast<int>(desc.clientExtent.width),
                                              static_cast<int>(desc.clientExtent.height),
                                              desc.title.c_str());
    if (window == nullptr) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "glfw window creation failed"}.WithContext("GlfwWindow::Create");
    }

    return std::unique_ptr<GlfwWindow>(new GlfwWindow(api, window, desc, std::move(token).Value()));
}

GlfwWindow::GlfwWindow(IGlfwApi& api, GLFWwindow* window, WindowDesc desc, GlfwRuntime::Token runtimeToken)
    : api_(api),
      window_(window),
      desc_(std::move(desc)),
      framebufferExtent_(desc_.clientExtent),
      runtimeToken_(std::move(runtimeToken)) {
    WindowRegistry()[window_] = this;

    api_.SetFramebufferSizeCallback(window_, &GlfwWindow::StaticFramebufferSizeCallback);
    api_.SetWindowSizeCallback(window_, &GlfwWindow::StaticWindowSizeCallback);
    api_.SetWindowCloseCallback(window_, &GlfwWindow::StaticCloseCallback);

    int fbWidth = 0;
    int fbHeight = 0;
    api_.GetFramebufferSize(window_, &fbWidth, &fbHeight);
    if (fbWidth > 0 && fbHeight > 0) {
        framebufferExtent_ = Extent{static_cast<std::uint32_t>(fbWidth), static_cast<std::uint32_t>(fbHeight)};
    }

    int winWidth = 0;
    int winHeight = 0;
    api_.GetWindowSize(window_, &winWidth, &winHeight);
    if (winWidth > 0 && winHeight > 0) {
        desc_.clientExtent = Extent{static_cast<std::uint32_t>(winWidth), static_cast<std::uint32_t>(winHeight)};
    }
}

GlfwWindow::~GlfwWindow() {
    WindowRegistry().erase(window_);
    if (window_ != nullptr) {
        api_.DestroyWindow(window_);
        window_ = nullptr;
    }
}

void GlfwWindow::PollEvents() {
    api_.PollEvents();
}

bool GlfwWindow::ShouldClose() const {
    return closeRequested_ || api_.WindowShouldClose(window_);
}

void GlfwWindow::RequestClose() {
    if (!closeRequested_) {
        closeRequested_ = true;
        events_.push_back(CloseEvent{});
    }
    api_.SetWindowShouldClose(window_, true);
}

Extent GlfwWindow::ClientExtent() const {
    return desc_.clientExtent;
}

Extent GlfwWindow::FramebufferExtent() const {
    return framebufferExtent_;
}

NativeWindowHandle GlfwWindow::NativeHandle() const {
    void* hwnd = api_.GetWin32Window(window_);
    void* instance = api_.GetModuleInstance();
    auto handle = NativeWindowHandle::TryWindows(instance, hwnd);
    return handle ? std::move(handle).Value() : NativeWindowHandle{};
}

std::vector<PlatformEvent> GlfwWindow::DrainEvents() {
    std::vector<PlatformEvent> drained;
    drained.reserve(events_.size());
    while (!events_.empty()) {
        drained.push_back(std::move(events_.front()));
        events_.pop_front();
    }
    return drained;
}

void GlfwWindow::StaticFramebufferSizeCallback(GLFWwindow* window, int width, int height) {
    auto it = WindowRegistry().find(window);
    if (it != WindowRegistry().end()) {
        it->second->OnFramebufferSize(width, height);
    }
}

void GlfwWindow::StaticWindowSizeCallback(GLFWwindow* window, int width, int height) {
    auto it = WindowRegistry().find(window);
    if (it != WindowRegistry().end()) {
        it->second->OnWindowSize(width, height);
    }
}

void GlfwWindow::StaticCloseCallback(GLFWwindow* window) {
    auto it = WindowRegistry().find(window);
    if (it != WindowRegistry().end()) {
        it->second->OnClose();
    }
}

void GlfwWindow::OnFramebufferSize(int width, int height) {
    framebufferExtent_ = Extent{static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height)};
    events_.push_back(FramebufferResizeEvent{framebufferExtent_});
}

void GlfwWindow::OnWindowSize(int width, int height) {
    desc_.clientExtent = Extent{static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height)};
    events_.push_back(WindowResizeEvent{desc_.clientExtent});
}

void GlfwWindow::OnClose() {
    if (!closeRequested_) {
        closeRequested_ = true;
        events_.push_back(CloseEvent{});
    }
}

}  // namespace sparrow::platform
