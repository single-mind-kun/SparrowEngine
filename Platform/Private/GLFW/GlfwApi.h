#pragma once

#include <GLFW/glfw3.h>

namespace sparrow::platform {

// 后端无关的 GLFW 调用面：把真实 GLFW 与测试 Fake 解耦。
// 该头仅存在于 Platform Private，公共接口不暴露任何 GLFW 类型。
class IGlfwApi {
public:
    virtual ~IGlfwApi() = default;

    virtual bool Init() = 0;
    virtual void Terminate() = 0;
    virtual void WindowHint(int hint, int value) = 0;
    virtual GLFWwindow* CreateGLFWWindow(int width, int height, const char* title) = 0;
    virtual void DestroyWindow(GLFWwindow* window) = 0;
    virtual bool WindowShouldClose(GLFWwindow* window) = 0;
    virtual void SetWindowShouldClose(GLFWwindow* window, bool value) = 0;
    virtual void SetFramebufferSizeCallback(GLFWwindow* window, GLFWframebuffersizefun cb) = 0;
    virtual void SetWindowSizeCallback(GLFWwindow* window, GLFWwindowsizefun cb) = 0;
    virtual void SetWindowCloseCallback(GLFWwindow* window, GLFWwindowclosefun cb) = 0;
    virtual void PollEvents() = 0;
    virtual void GetFramebufferSize(GLFWwindow* window, int* width, int* height) = 0;
    virtual void GetWindowSize(GLFWwindow* window, int* width, int* height) = 0;
    virtual void* GetWin32Window(GLFWwindow* window) = 0;
    virtual void* GetModuleInstance() = 0;
};

}  // namespace sparrow::platform
