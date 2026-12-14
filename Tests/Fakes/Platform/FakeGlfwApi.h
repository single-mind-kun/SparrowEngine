#pragma once

#include "GLFW/GlfwApi.h"

#include <unordered_map>

namespace sparrow::test {

// CPU-only GLFW 替身：记录调用并允许测试触发回调。
class FakeGlfwApi : public sparrow::platform::IGlfwApi {
public:
    bool Init() override {
        ++initCalls;
        return initResult;
    }

    void Terminate() override {
        ++terminateCalls;
    }

    void WindowHint(int hint, int value) override {
        hints[hint] = value;
    }

    GLFWwindow* CreateGLFWWindow(int, int, const char*) override {
        ++createCalls;
        return createWindowResult;
    }

    void DestroyWindow(GLFWwindow*) override {
        ++destroyCalls;
    }

    bool WindowShouldClose(GLFWwindow*) override {
        return shouldCloseFlag;
    }

    void SetWindowShouldClose(GLFWwindow*, bool value) override {
        shouldCloseFlag = value;
    }

    void SetFramebufferSizeCallback(GLFWwindow*, GLFWframebuffersizefun cb) override {
        fbCallback = cb;
    }

    void SetWindowSizeCallback(GLFWwindow*, GLFWwindowsizefun cb) override {
        sizeCallback = cb;
    }

    void SetWindowCloseCallback(GLFWwindow*, GLFWwindowclosefun cb) override {
        closeCallback = cb;
    }

    void PollEvents() override {
        ++pollCalls;
    }

    void GetFramebufferSize(GLFWwindow*, int* width, int* height) override {
        *width = fbWidth;
        *height = fbHeight;
    }

    void GetWindowSize(GLFWwindow*, int* width, int* height) override {
        *width = winWidth;
        *height = winHeight;
    }

    void* GetWin32Window(GLFWwindow*) override {
        return win32Window;
    }

    void* GetModuleInstance() override {
        return moduleInstance;
    }

    // 测试辅助：模拟 GLFW 触发回调。
    void FireFramebufferSize(int width, int height) {
        if (fbCallback) {
            fbCallback(createWindowResult, width, height);
        }
    }

    void FireWindowSize(int width, int height) {
        if (sizeCallback) {
            sizeCallback(createWindowResult, width, height);
        }
    }

    void FireClose() {
        if (closeCallback) {
            closeCallback(createWindowResult);
        }
    }

    int Hint(int hint) const {
        auto it = hints.find(hint);
        return it != hints.end() ? it->second : -1;
    }

    bool initResult = true;
    int initCalls = 0;
    int terminateCalls = 0;
    int createCalls = 0;
    int destroyCalls = 0;
    int pollCalls = 0;
    GLFWwindow* createWindowResult = reinterpret_cast<GLFWwindow*>(0x1);
    bool shouldCloseFlag = false;
    int fbWidth = 0;
    int fbHeight = 0;
    int winWidth = 0;
    int winHeight = 0;
    void* win32Window = nullptr;
    void* moduleInstance = reinterpret_cast<void*>(0x10);
    std::unordered_map<int, int> hints;
    GLFWframebuffersizefun fbCallback = nullptr;
    GLFWwindowsizefun sizeCallback = nullptr;
    GLFWwindowclosefun closeCallback = nullptr;
};

}  // namespace sparrow::test
