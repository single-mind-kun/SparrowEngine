# P1.C04 GLFW Window Backend Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 用 GLFW 实现 Platform 窗口契约，在 Windows 提供事件和 Win32 原生句柄，同时保持无图形 API 窗口运行。

**Architecture:** GLFW 仅位于 Platform Private；共享 Runtime 管理 init/terminate 和活动窗口计数。回调转换为 value events，工厂注册是应用看到的唯一 Backend 入口。

**Tech Stack:** C++17、GLFW、Win32、CMake/CTest、Foundation、Platform contracts。

---

## 文件结构

- 前置：P1.C03 已验证归档；执行前创建 Superpowers worktree。
- 创建：`Platform/Private/GLFW/{GlfwApi,GlfwRuntime,GlfwWindow}.h/.cpp`、`Platform/Private/GLFW/RegisterGlfwWindowBackend.cpp`。
- 创建：`Tests/Platform/GlfwRuntimeTests.cpp`、`GlfwWindowCallbackTests.cpp`、`GlfwWindowSmoke.cpp`。
- 修改：Platform/Tests CMake、旧 GLFW 包装、`tasks.md`。

### Task 1: 共享 GLFW Runtime

**Files:** Create `GlfwApi.h`, `GlfwRuntime.h/.cpp`, `GlfwRuntimeTests.cpp`.

- [ ] **Step 1: 写首末窗口与失败清理测试**

```cpp
SP_TEST(glfw_runtime_initializes_once_and_terminates_last) {
    FakeGlfwApi api; { auto a=GlfwRuntime::Acquire(api).Value(); auto b=GlfwRuntime::Acquire(api).Value(); SP_CHECK(api.initCalls == 1); }
    SP_CHECK(api.terminateCalls == 1);
}
SP_TEST(glfw_runtime_does_not_terminate_failed_init) {
    FakeGlfwApi api; api.initResult = GLFW_FALSE; SP_CHECK(!GlfwRuntime::Acquire(api));
    SP_CHECK(api.terminateCalls == 0);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-runtime`
Expected: FAIL，Runtime 不存在。

- [ ] **Step 3: 写最小实现**

`IGlfwApi` 封装 init/terminate/window calls；`GlfwRuntime::Acquire` 使用进程级 mutex、refCount 和 initialized，0→1 调用 init，最后 owner 销毁时 terminate；失败不增加计数。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-runtime --output-on-failure`
Expected: 两用例通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Platform/Private/GLFW Tests/Platform openspec/changes/p1-04-add-glfw-window-backend/tasks.md
git commit -m "feat: manage shared glfw runtime"
```

### Task 2: GLFW_NO_API 窗口 RAII

**Files:** Create `GlfwWindow.h/.cpp`; Modify `GlfwApi.h`, tests.

- [ ] **Step 1: 写窗口 hint 和清理失败测试**

```cpp
SP_TEST(glfw_window_requests_no_client_api) {
    FakeGlfwApi api; auto window = GlfwWindow::Create(api, {{800,600},"test",true});
    SP_CHECK(api.Hint(GLFW_CLIENT_API) == GLFW_NO_API && window);
}
SP_TEST(glfw_window_failure_destroys_no_partial_window) {
    FakeGlfwApi api; api.createWindowResult = nullptr; SP_CHECK(!GlfwWindow::Create(api, ValidDesc()));
    SP_CHECK(api.destroyCalls == 0);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-window-create`
Expected: FAIL，GlfwWindow 不存在。

- [ ] **Step 3: 写最小实现**

Create 依次设置 `GLFW_CLIENT_API=GLFW_NO_API` 和 resizable hint，再创建窗口；失败返回带 GLFW error text 的 `BackendFailure`；析构仅对非空 `GLFWwindow*` 调用一次 destroy。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-window-create`
Expected: hint、失败和单次销毁用例通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Platform Tests openspec/changes/p1-04-add-glfw-window-backend/tasks.md
git commit -m "feat: create no-api glfw windows"
```

### Task 3: 回调到 PlatformEvent 的转换

**Files:** Modify `GlfwWindow.h/.cpp`; Create `GlfwWindowCallbackTests.cpp`.

- [ ] **Step 1: 写回调失败测试**

```cpp
SP_TEST(glfw_callbacks_update_cache_before_queueing) {
    auto w = MakeFakeGlfwWindow(); w.FireFramebufferSize(1280,720); w.FireClose();
    auto events = w.DrainEvents();
    SP_CHECK(w.FramebufferExtent() == Extent{1280,720});
    SP_CHECK(std::holds_alternative<FramebufferResizeEvent>(events[0]));
    SP_CHECK(w.ShouldClose());
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-callbacks`
Expected: FAIL，回调未注册或无事件。

- [ ] **Step 3: 写最小实现**

设置 user pointer 为 `GlfwWindow*`；close/window-size/framebuffer-size 静态回调取回对象，先更新状态/缓存再 `events_.push_back(...)`；`PollEvents` 调 GLFW poll，`RequestClose` 同步 GLFW flag。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-callbacks`
Expected: 顺序、缓存和关闭状态通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Platform Tests openspec/changes/p1-04-add-glfw-window-backend/tasks.md
git commit -m "feat: translate glfw window events"
```

### Task 4: Win32 NativeWindowHandle

**Files:** Modify `GlfwApi.h`, `GlfwWindow.cpp`; Create/Modify native-handle tests and architecture scan.

- [ ] **Step 1: 写有效句柄测试**

```cpp
SP_TEST(glfw_window_returns_windows_native_handle) {
    FakeGlfwApi api; api.win32Window = reinterpret_cast<void*>(0x22);
    auto w = MakeWindow(api); auto h = w.NativeHandle().AsWindows();
    SP_CHECK(h && h.Value().instance && h.Value().window == api.win32Window);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-native-handle`
Expected: FAIL，句柄为空。

- [ ] **Step 3: 写最小实现**

只在 `.cpp` 定义 `GLFW_EXPOSE_NATIVE_WIN32` 并包含 `glfw3native.h/windows.h`；使用 `GetModuleHandleW(nullptr)` 和 `glfwGetWin32Window` 创建 tagged handle，任一为空返回 `InvalidState`。

- [ ] **Step 4: 验证 GREEN 和边界**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-native-handle; rg -n "GLFW|windows.h" Platform/Public`
Expected: 测试通过，Public 扫描无匹配。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Platform Tests openspec/changes/p1-04-add-glfw-window-backend/tasks.md
git commit -m "feat: expose tagged win32 window handle"
```

### Task 5: 工厂注册、旧实现迁移与 smoke

**Files:** Create `RegisterGlfwWindowBackend.cpp`, `GlfwWindowSmoke.cpp`; Modify factory, CMake, legacy files, `tasks.md`.

- [ ] **Step 1: 写工厂和 smoke 入口**

```cpp
int main() {
    RegisterGlfwWindowBackend();
    auto w = WindowFactory::Create({{320,240},"glfw-smoke",false});
    if (!w) return 2; w.Value()->PollEvents(); return 0;
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R platform.glfw-smoke`
Expected: FAIL，Backend 未注册或测试不存在。

- [ ] **Step 3: 最小接入**

注册函数把 `GlfwWindow::Create` 安装到 `WindowFactory`；旧 `SpGLFWwindow` 从构建移除，Sandbox 只调用注册函数/公共工厂；smoke 标记 `integration;smoke`，不创建 Vulkan 对象。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; ctest --preset windows-msvc-debug -R platform.glfw-smoke; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-04-add-glfw-window-backend --type change --strict --json --no-interactive`
Expected: CPU 测试和真实窗口 smoke 通过，Release 构建通过，OpenSpec 有效。

- [ ] **Step 5: 更新 3.1/3.2 并提交**

```powershell
git add Platform Sample Tests openspec/changes/p1-04-add-glfw-window-backend/tasks.md
git commit -m "feat: register glfw window backend"
```

## 完成门禁

Requirement 映射：生命周期→Task 1/2；事件→Task 3；Win32 句柄→Task 4；无 GPU 运行→Task 5。OpenSpec verify 通过后才能归档。
