# P1.C03 Platform Window Contract Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 定义无 GLFW/Vulkan 泄漏的窗口生命周期、事件、尺寸和原生句柄契约，并提供 CPU-only Fake Window。

**Architecture:** Platform Public 仅依赖 Foundation；`IWindow` 使用唯一所有权和 value-event 队列。Fake 实现在独立测试 target，旧 `SpWindow` 通过临时适配器迁移。

**Tech Stack:** C++17、CMake/CTest、Foundation Result、MSVC、OpenSpec。

---

## 执行约束与文件结构

- 前置：P1.C02 已验证归档；执行前使用 `superpowers:using-git-worktrees`。
- 创建：`Platform/Public/Sparrow/Platform/{WindowTypes,NativeWindowHandle,IWindow,WindowFactory}.h`、`Platform/Private/WindowFactory.cpp`。
- 创建：`Tests/Fakes/Platform/FakeWindow.{h,cpp}`、`Tests/Platform/{WindowTypes,NativeWindowHandle,WindowContract}Tests.cpp`、`Tests/Architecture/PlatformPublicHeaders.cpp`。
- 修改：Platform/Tests CMake、旧 `SpWindow` 适配和当前 `tasks.md`。

### Task 1: 窗口 value types 与参数校验

**Files:** Create `WindowTypes.h`, `WindowTypesTests.cpp`; Modify Platform/Tests CMake.

- [ ] **Step 1: 写失败测试**

```cpp
SP_TEST(window_desc_rejects_zero_extent) {
    auto result = sparrow::platform::ValidateWindowDesc({{0, 600}, "Sandbox", true});
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}
SP_TEST(framebuffer_resize_is_value_event) {
    using namespace sparrow::platform;
    PlatformEvent e{FramebufferResizeEvent{{1280, 720}}};
    SP_CHECK(std::get<FramebufferResizeEvent>(e).extent.width == 1280);
}
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_platform_contract_tests`
Expected: FAIL，缺少窗口类型。

- [ ] **Step 3: 写最小类型**

定义 `Extent{uint32_t width,height}`、`WindowDesc{Extent clientExtent; std::string title; bool resizable}`、`WindowError`，以及 `CloseEvent/WindowResizeEvent/FramebufferResizeEvent` 的 `std::variant PlatformEvent`；`ValidateWindowDesc` 拒绝任一零尺寸或空标题。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R platform.window-types --output-on-failure`
Expected: 参数和事件测试通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Platform Tests openspec/changes/p1-03-define-platform-window-contract/tasks.md
git commit -m "feat: define platform window value types"
```

### Task 2: NativeWindowHandle 安全访问

**Files:** Create `NativeWindowHandle.h`, `NativeWindowHandleTests.cpp`.

- [ ] **Step 1: 写平台匹配失败测试**

```cpp
SP_TEST(native_handle_rejects_wrong_platform) {
    auto h = sparrow::platform::NativeWindowHandle::TryWindows(reinterpret_cast<void*>(1), reinterpret_cast<void*>(2)).Value();
    SP_CHECK(h.Platform() == sparrow::platform::PlatformTag::Windows);
    SP_CHECK(!h.AsXcb());
}
SP_TEST(native_handle_rejects_null_windows_fields) {
    SP_CHECK(!sparrow::platform::NativeWindowHandle::TryWindows(nullptr, nullptr));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R platform.native-handle`
Expected: FAIL，类型不存在。

- [ ] **Step 3: 写最小实现**

定义 `PlatformTag { Unknown, Windows, Xcb, Cocoa }`；句柄内部只保存 `PlatformTag` 和两个 `void*`，提供 `TryWindows`、`AsWindows`、`AsXcb`，错误访问返回 `Result<WindowsNativeHandle>`，公共头不包含 `windows.h`。

- [ ] **Step 4: 验证 GREEN 和 include 扫描**

Run: `ctest --preset windows-msvc-debug -R platform.native-handle; rg -n "GLFW|vulkan|windows.h" Platform/Public/Sparrow/Platform`
Expected: 测试通过，扫描无匹配。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Platform/Public Tests/Platform openspec/changes/p1-03-define-platform-window-contract/tasks.md
git commit -m "feat: add tagged native window handles"
```

### Task 3: IWindow、工厂和公共边界

**Files:** Create `IWindow.h`, `WindowFactory.h`, `WindowFactory.cpp`, `PlatformPublicHeaders.cpp`.

- [ ] **Step 1: 写 wished-for API consumer**

```cpp
static_assert(!std::is_copy_constructible_v<sparrow::platform::IWindow>);
void Consume(sparrow::platform::IWindow& w) {
    w.PollEvents(); (void)w.ShouldClose(); (void)w.ClientExtent();
    (void)w.FramebufferExtent(); (void)w.NativeHandle();
    for (auto&& event : w.DrainEvents()) { (void)event; }
}
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_platform_public_headers`
Expected: FAIL，接口/target 尚不存在。

- [ ] **Step 3: 写最小接口**

`IWindow` 定义上述查询、`RequestClose()` 和 `DrainEvents()`；`WindowFactory` 保存 `CreateWindowFn = Result<std::unique_ptr<IWindow>>(*)(const WindowDesc&)`，未注册时返回 `Unsupported`。只声明唯一所有权，不暴露 Backend 类型。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_platform_public_headers; ctest --preset windows-msvc-debug -R platform.headers`
Expected: consumer 独立编译通过，不链接 GLFW/Vulkan。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Platform Tests openspec/changes/p1-03-define-platform-window-contract/tasks.md
git commit -m "feat: define platform window interface"
```

### Task 4: Fake Window 行为

**Files:** Create `Tests/Fakes/Platform/FakeWindow.h`, `FakeWindow.cpp`, `WindowContractTests.cpp`.

- [ ] **Step 1: 写事件顺序与缓存失败测试**

```cpp
SP_TEST(fake_window_preserves_event_order_and_extent) {
    FakeWindow w({{800,600}, "test", true});
    w.Inject(FramebufferResizeEvent{{1024,768}}); w.Inject(CloseEvent{});
    auto events = w.DrainEvents();
    SP_CHECK(events.size() == 2 && w.FramebufferExtent() == Extent{1024,768});
    SP_CHECK(w.ShouldClose());
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R platform.fake-window`
Expected: FAIL，Fake 不存在。

- [ ] **Step 3: 写最小 Fake**

Fake 持有 `WindowDesc`、两个 Extent、`bool closeRequested`、`deque<PlatformEvent>` 和调用记录；`Inject` 在入队时同步对应缓存，`DrainEvents` 保序移动并清空队列。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R "platform.(fake-window|window-contract)"`
Expected: 所有 CPU-only 契约通过且未创建真实窗口。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Tests/Fakes Tests/Platform openspec/changes/p1-03-define-platform-window-contract/tasks.md
git commit -m "test: add fake platform window"
```

### Task 5: 旧调用适配与完整验证

**Files:** Modify `Platform/Public/SpWindow.h`, `Platform/Private/SpWindow.cpp`, Core/Sandbox compile consumers, CMake, `tasks.md`.

- [ ] **Step 1: 写 Core 无 GLFW 链接探针**

添加 `sparrow_platform_contract_consumer`，只链接 `sparrow::platform`，包含 `WindowFactory.h` 并调用未注册工厂，断言得到 `Unsupported`。

- [ ] **Step 2: 验证现状 RED**

Run: `rg -n "GLFW|SpGLFW" Core Sample/SandBox Platform/Public`
Expected: 旧公共/应用调用仍存在匹配。

- [ ] **Step 3: 最小适配迁移**

让旧 `SpWindow` 仅包装 `std::unique_ptr<IWindow>`，转发 `ShouldClose/PollEvents`；删除其公共 GLFW include。Core 与 CPU consumer 不链接 GLFW，具体后端选择留给 C04。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; cmake --build --preset windows-msvc-release; rg -n "GLFW|vulkan|Vk[A-Z]" Platform/Public/Sparrow/Platform; openspec.cmd validate p1-03-define-platform-window-contract --type change --strict --json --no-interactive`
Expected: 全部通过且扫描无匹配。

- [ ] **Step 5: 更新 3.1/3.2 并提交**

```powershell
git add Platform Core Sample Tests openspec/changes/p1-03-define-platform-window-contract/tasks.md
git commit -m "refactor: migrate callers to window contract"
```

## 完成门禁

Requirement 映射：创建/生命周期→Task 1/3；事件→Task 4；原生句柄→Task 2；无后端公共接口→Task 3/5。完成后运行 OpenSpec verify，未验证前不归档。
