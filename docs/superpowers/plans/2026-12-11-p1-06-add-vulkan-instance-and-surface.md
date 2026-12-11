# P1.C06 Vulkan Instance and Surface Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 创建隐藏原生对象的 Vulkan Backend target，可靠管理 Vulkan 1.3 Instance、Validation/Debug Messenger 和 Win32 Surface。

**Architecture:** `sparrow_backend_vulkan` 依赖 Foundation、Platform、RHI 与 Vulkan SDK；Vulkan 头只在 Backend 内出现。可注入的 instance dispatch 负责单元测试，真实 loader 负责标记为 GPU/integration 的 smoke。

**Tech Stack:** C++17、Vulkan 1.3、VK_EXT_debug_utils、Win32 Surface、CMake/CTest、OpenSpec。

---

## 文件结构

- 前置：P1.C04、P1.C05 已验证归档；执行前创建 Superpowers worktree。
- 创建：`Core/Backends/Vulkan/CMakeLists.txt`、Public `RegisterVulkanBackend.h`，Private `VulkanInstanceApi.h`、`VulkanInstance.h/.cpp`、`VulkanDiagnostics.h/.cpp`、`VulkanSurface.h/.cpp`、`VulkanBackend.h/.cpp`。
- 创建：`Tests/Backends/Vulkan/{InstanceSelection,Diagnostics,SurfaceLifecycle}Tests.cpp`、`VulkanInstanceSmoke.cpp`、`VulkanSurfaceSmoke.cpp`。
- 修改：根/Tests CMake、RHI registry hookup、`tasks.md`。

### Task 1: Backend target、注册和私有边界

**Files:** Create Backend CMake/Public registration/Private backend, `Tests/Architecture/VulkanBoundaryTests.cmake`; Modify root CMake.

- [ ] **Step 1: 写注册失败测试**

```cpp
SP_TEST(vulkan_factory_is_available_only_after_registration) {
    BackendRegistry registry;
    SP_CHECK(!registry.Create({GraphicsBackend::Vulkan, false}));
    RegisterVulkanBackend(registry);
    SP_CHECK(registry.HasFactory(GraphicsBackend::Vulkan));
}
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --preset windows-msvc --fresh`
Expected: FAIL，Backend target/注册函数不存在。

- [ ] **Step 3: 写最小 target 和注册函数**

声明 `sparrow_backend_vulkan`/`sparrow::backend_vulkan`，PRIVATE 链接 `Vulkan::Vulkan`，PUBLIC 只提供 `void RegisterVulkanBackend(BackendRegistry&)`；创建 factory 返回仅实现 `IBackend` 的 `VulkanBackend`。架构脚本禁止 `Core/RHI/Public` 和 `Platform/Public` 出现 Vulkan 标识。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_backend_vulkan; ctest --preset windows-msvc-debug -R architecture.vulkan-boundary`
Expected: target 构建且边界扫描通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add CMakeLists.txt Core/Backends Tests openspec/changes/p1-06-add-vulkan-instance-and-surface/tasks.md
git commit -m "feat: establish private vulkan backend"
```

### Task 2: Vulkan 1.3 Instance 与缺失项诊断

**Files:** Create `VulkanInstanceApi.h`, `VulkanInstance.h/.cpp`, `InstanceSelectionTests.cpp`.

- [ ] **Step 1: 写扩展/层失败测试**

```cpp
SP_TEST(instance_reports_exact_missing_extension) {
    FakeInstanceApi api; api.extensions = {VK_KHR_SURFACE_EXTENSION_NAME};
    auto result = VulkanInstance::Create(api, Required({"VK_KHR_surface","VK_KHR_win32_surface"}), false);
    SP_CHECK(!result && result.ErrorValue().message.find("VK_KHR_win32_surface") != std::string::npos);
}
SP_TEST(instance_requests_api_1_3) {
    FakeInstanceApi api = FullyCapableApi(); auto instance = VulkanInstance::Create(api, RequiredExtensions(), false);
    SP_CHECK(instance && api.requestedApiVersion == VK_API_VERSION_1_3);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.instance-selection`
Expected: FAIL，Instance 创建器不存在。

- [ ] **Step 3: 写最小实现**

先枚举 extension/layer 到 set，再按请求顺序收集缺失名称；任一缺失直接返回 `NotFound`，否则构造 `VkApplicationInfo.apiVersion=VK_API_VERSION_1_3` 和 `VkInstanceCreateInfo`。`VkResult` 非成功转换为 `BackendFailure`，上下文固定为 `vkCreateInstance`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.instance-selection --output-on-failure`
Expected: 成功、缺失 extension、缺失 layer 和 VkResult 传播通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-06-add-vulkan-instance-and-surface/tasks.md
git commit -m "feat: create validated vulkan 1.3 instance"
```

### Task 3: Validation 与 Debug Messenger

**Files:** Create `VulkanDiagnostics.h/.cpp`, `DiagnosticsTests.cpp`; Modify instance creation.

- [ ] **Step 1: 写回调级别和计数测试**

```cpp
SP_TEST(validation_error_is_logged_and_counted) {
    VectorLogSink sink; VulkanDiagnostics d(sink);
    d.OnMessage(VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, "bad layout");
    SP_CHECK(d.ErrorCount() == 1 && sink.records[0].message.find("bad layout") != std::string::npos);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.diagnostics`
Expected: FAIL，diagnostics 不存在。

- [ ] **Step 3: 写最小实现**

Diagnostics 用 atomic error count；callback 将 Vulkan severity 映射为 Foundation `LogLevel`，记录 type/text，始终返回 `VK_FALSE` 且不抛异常。Debug 配置请求 `VK_LAYER_KHRONOS_validation` 和 debug utils；显式关闭时不创建 messenger。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.diagnostics`
Expected: 各 severity 映射和 error count 通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-06-add-vulkan-instance-and-surface/tasks.md
git commit -m "feat: add vulkan validation diagnostics"
```

### Task 4: Win32 Surface 与逆序销毁

**Files:** Create `VulkanSurface.h/.cpp`, `SurfaceLifecycleTests.cpp`; Modify Backend owner.

- [ ] **Step 1: 写无效句柄与销毁顺序测试**

```cpp
SP_TEST(surface_rejects_invalid_native_handle_without_vk_call) {
    FakeInstanceApi api; auto result = VulkanSurface::Create(api, instance, NativeWindowHandle{});
    SP_CHECK(!result && api.createSurfaceCalls == 0);
}
SP_TEST(backend_destroys_surface_messenger_instance_in_order) {
    FakeInstanceApi api; { auto backend = MakeCompleteBackend(api); }
    SP_CHECK(api.events == std::vector<std::string>({"DestroySurface","DestroyMessenger","DestroyInstance"}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.surface-lifecycle`
Expected: FAIL，Surface owner 不存在。

- [ ] **Step 3: 写最小实现**

调用 `AsWindows()` 成功后填充 `VkWin32SurfaceCreateInfoKHR`；失败返回 `InvalidNativeHandle`（加入 ErrorCode），不调用 Vulkan。Backend 成员声明顺序或显式 `Reset()` 保证 Surface→Messenger→Instance；每次销毁后 handle 置 null。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.surface-lifecycle`
Expected: 空/错平台、创建失败、单次销毁和顺序均通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Foundation Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-06-add-vulkan-instance-and-surface/tasks.md
git commit -m "feat: manage win32 vulkan surfaces"
```

### Task 5: 真实 loader 集成与门禁

**Files:** Create two smoke executables; Modify tests CMake and `tasks.md`.

- [ ] **Step 1: 写真实 smoke 入口**

Instance smoke 创建/销毁无 Surface Backend；Surface smoke 注册 GLFW、创建窗口、取 NativeWindowHandle、创建/销毁 Surface，并以 diagnostics error count 非零返回 3。

- [ ] **Step 2: 验证 smoke 先失败**

Run: `ctest --preset windows-msvc-debug -R "vulkan.(instance|surface)-smoke" --output-on-failure`
Expected: 在接线前 FAIL 或测试未注册。

- [ ] **Step 3: 注册环境标签**

将 instance smoke 标记 `integration;gpu`，surface smoke 标记 `integration;gpu;smoke`，超时 30 秒；Debug 默认 validation ON，Release 默认 OFF，可由 `SPARROW_VULKAN_VALIDATION` 覆盖。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; ctest --preset windows-msvc-debug -L gpu; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-06-add-vulkan-instance-and-surface --type change --strict --json --no-interactive`
Expected: 单元/GPU 测试、Release 和 strict validation 通过，Validation error=0。

- [ ] **Step 5: 更新 3.1/3.2 并提交**

```powershell
git add Core/Backends/Vulkan Tests openspec/changes/p1-06-add-vulkan-instance-and-surface/tasks.md
git commit -m "test: verify vulkan instance and surface lifecycle"
```

## 完成门禁

Requirement 映射：Instance→Task 2；Validation→Task 3；Surface→Task 4；逆序销毁→Task 4/5。先 OpenSpec verify，再归档。
