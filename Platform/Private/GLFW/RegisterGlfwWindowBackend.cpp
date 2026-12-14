#include "GlfwApi.h"
#include "GlfwWindow.h"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>

#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <memory>
#include <utility>

namespace sparrow::platform {
namespace {

class RealGlfwApi : public IGlfwApi {
public:
    bool Init() override {
        return glfwInit() == GLFW_TRUE;
    }

    void Terminate() override {
        glfwTerminate();
    }

    void WindowHint(int hint, int value) override {
        glfwWindowHint(hint, value);
    }

    GLFWwindow* CreateGLFWWindow(int width, int height, const char* title) override {
        return glfwCreateWindow(width, height, title, nullptr, nullptr);
    }

    void DestroyWindow(GLFWwindow* window) override {
        glfwDestroyWindow(window);
    }

    bool WindowShouldClose(GLFWwindow* window) override {
        return glfwWindowShouldClose(window) == GLFW_TRUE;
    }

    void SetWindowShouldClose(GLFWwindow* window, bool value) override {
        glfwSetWindowShouldClose(window, value ? GLFW_TRUE : GLFW_FALSE);
    }

    void SetFramebufferSizeCallback(GLFWwindow* window, GLFWframebuffersizefun cb) override {
        glfwSetFramebufferSizeCallback(window, cb);
    }

    void SetWindowSizeCallback(GLFWwindow* window, GLFWwindowsizefun cb) override {
        glfwSetWindowSizeCallback(window, cb);
    }

    void SetWindowCloseCallback(GLFWwindow* window, GLFWwindowclosefun cb) override {
        glfwSetWindowCloseCallback(window, cb);
    }

    void PollEvents() override {
        glfwPollEvents();
    }

    void GetFramebufferSize(GLFWwindow* window, int* width, int* height) override {
        glfwGetFramebufferSize(window, width, height);
    }

    void GetWindowSize(GLFWwindow* window, int* width, int* height) override {
        glfwGetWindowSize(window, width, height);
    }

    void* GetWin32Window(GLFWwindow* window) override {
        return static_cast<void*>(glfwGetWin32Window(window));
    }

    void* GetModuleInstance() override {
        return static_cast<void*>(GetModuleHandleW(nullptr));
    }
};

RealGlfwApi& Api() {
    static RealGlfwApi api;
    return api;
}

}  // namespace

void RegisterGlfwWindowBackend() {
    WindowFactory::Register([](const WindowDesc& desc) -> sparrow::Result<std::unique_ptr<IWindow>> {
        auto window = GlfwWindow::Create(Api(), desc);
        if (!window) {
            return window.ErrorValue();
        }
        return std::unique_ptr<IWindow>(std::move(window).Value());
    });
}

}  // namespace sparrow::platform
