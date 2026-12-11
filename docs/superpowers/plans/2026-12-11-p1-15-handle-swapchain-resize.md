# P1.C15 Swapchain Resize Handling Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 在 framebuffer resize、最小化、恢复与 Acquire/Present 失效时暂停或安全重建 Swapchain，并继续绘制三角形。

**Architecture:** Renderer 使用 `Active/PausedZeroExtent/RecreatePending/Failed` 状态和最新 extent；事件只提出请求。MVP 在所有 frame fence 完成后 Device WaitIdle，再逆序替换 Swapchain 依赖。

**Tech Stack:** C++17、Platform events、RHI/Fake/Vulkan、Renderer、CMake/CTest。

---

## 文件结构

- 前置：P1.C14 已验证归档。
- 创建：`Core/Renderer/Private/SwapchainRecreateController.h/.cpp`、`Tests/Renderer/{ResizeState,ZeroExtent,SwapchainRecreate,PipelineRecreate}Tests.cpp`、`Tests/Applications/ResizeSmoke.cpp`。
- 修改：Renderer Public/Private、TrianglePass、Sandbox event loop、CMake、`tasks.md`。

### Task 1: Resize/Recreate 状态机合并

**Files:** Create controller/state tests; Modify Renderer states.

- [ ] **Step 1: 写事件与 RHI 状态去重测试**

```cpp
SP_TEST(recreate_requests_collapse_to_latest_nonzero_extent) {
    RecreateController c; c.OnFramebufferExtent({800,600}); c.OnAcquire(OutOfDate); c.OnFramebufferExtent({1280,720}); c.OnPresent(Suboptimal);
    SP_CHECK(c.State()==RecreateState::Pending && (c.PendingExtent()==Extent{1280,720}));
    SP_CHECK(c.RequestGeneration()==1);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.resize-state`
Expected: FAIL，controller 不存在。

- [ ] **Step 3: 写最小状态机**

定义 `Active, PausedZeroExtent, RecreatePending, Failed`；非零 resize/OutOfDate/Suboptimal 只把 state 设 Pending，保留最新非零 extent，Pending 期间不重复增加 generation；零 extent 优先 Paused。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.resize-state`
Expected: 连续 resize、Acquire/Present 合并和最新 extent 通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-15-handle-swapchain-resize/tasks.md
git commit -m "feat: track swapchain recreate requests"
```

### Task 2: Platform framebuffer 事件接线

**Files:** Modify Renderer public event method/Sandbox; Create event tests.

- [ ] **Step 1: 写公共 Extent 接线测试**

```cpp
SP_TEST(framebuffer_event_only_passes_platform_extent) {
    auto r=MakeFakeRenderer(); PlatformEvent e=FramebufferResizeEvent{{1024,768}};
    DispatchWindowEvent(e,r); SP_CHECK((r.PendingExtent()==Extent{1024,768}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.resize-events`
Expected: FAIL，事件未接入。

- [ ] **Step 3: 写最小接线**

Renderer Public 提供 `OnFramebufferExtent(platform::Extent)` 或引擎共用 Extent；Sandbox visit `FramebufferResizeEvent` 并调用它，其他事件不影响 Swapchain。Public API 不接受 GLFW/Vulkan 类型。

- [ ] **Step 4: 验证 GREEN 与扫描**

Run: `ctest --preset windows-msvc-debug -R renderer.resize-events; rg -n "GLFW|Vk[A-Z]|vulkan" Core/Renderer/Public`
Expected: 测试通过，扫描无匹配。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core/Renderer Sample Tests/Renderer openspec/changes/p1-15-handle-swapchain-resize/tasks.md
git commit -m "feat: route framebuffer resize to renderer"
```

### Task 3: 零 extent 暂停/恢复

**Files:** Modify controller/Renderer; Create zero extent tests.

- [ ] **Step 1: 写无 GPU 工作与恢复测试**

```cpp
SP_TEST(zero_extent_pauses_without_gpu_calls) {
    auto r=MakeFakeRenderer(); r.OnFramebufferExtent({0,0});
    SP_CHECK(r.Tick()==FrameStatus::Paused);
    SP_CHECK(r.Events().NoneOf({"Acquire","Submit","Present","CreateSwapchain"}));
}
SP_TEST(nonzero_extent_resumes_through_one_recreate) { auto r=PausedRenderer(); r.OnFramebufferExtent({800,600}); SP_CHECK(r.Tick()==FrameStatus::NeedsRecreate); SP_CHECK(r.RecreateCount()==1); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.zero-extent`
Expected: FAIL，最小化仍 Acquire 或忙重建。

- [ ] **Step 3: 写最小暂停规则**

任一维为 0 时 BeginFrame 立即返回 Paused，不 wait/acquire/submit/present/recreate；主循环继续阻塞/轮询窗口事件，不在 Renderer 内 spin/sleep；恢复非零转 Pending，只重建一次。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.zero-extent`
Expected: 暂停无 GPU 事件、重复零 extent 无工作、恢复一次重建通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/Renderer Sample Tests/Renderer openspec/changes/p1-15-handle-swapchain-resize/tasks.md
git commit -m "feat: pause rendering at zero extent"
```

### Task 4: 安全 Swapchain 重建

**Files:** Modify RHI swapchain factory/Renderer; Create recreate tests.

- [ ] **Step 1: 写同步和资源顺序测试**

```cpp
SP_TEST(recreate_waits_before_destroying_old_swapchain) {
    auto r=RendererWithInflightFrame(); r.OnFramebufferExtent({1280,720}); SP_CHECK(r.Recreate());
    SP_CHECK(r.Events()==Strings({"WaitFrameFence0","WaitFrameFence1","DeviceWaitIdle","DestroyOldViews","DestroyOldSwapchain","CreateSwapchain:1280x720"}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.swapchain-recreate`
Expected: FAIL，Recreate 不存在。

- [ ] **Step 3: 写最小重建**

等待两个 frame fence，再 `Device::WaitIdle`；先创建新 swapchain 所需 config 数据，但旧原生资源在安全点按 views→swapchain 销毁；创建新资源成功才更新 Renderer 引用/extent，失败转 Failed 或可明确 Retry 的 Pending，绝不继续用旧失效 image。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.swapchain-recreate`
Expected: 成功顺序、创建失败、重复请求和旧 image 禁用通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Core/RHI Core/Renderer Tests/Renderer openspec/changes/p1-15-handle-swapchain-resize/tasks.md
git commit -m "feat: safely recreate swapchains"
```

### Task 5: Format 变化时 Pipeline 重建

**Files:** Modify TrianglePass/Renderer; Create pipeline recreate tests.

- [ ] **Step 1: 写同 format/变 format 测试**

```cpp
SP_TEST(same_format_keeps_pipeline) { auto r=MakeRenderer(Bgra()); r.Recreate({1024,768},Bgra()); SP_CHECK(r.Events().Count("CreatePipeline")==0); }
SP_TEST(changed_format_rebuilds_pipeline_before_next_frame) { auto r=MakeRenderer(Bgra()); r.Recreate({1024,768},Rgba()); SP_CHECK(r.Events().ContainsOrdered({"CreateSwapchain","CreatePipeline:Rgba","Draw"})); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.pipeline-recreate`
Expected: FAIL，format 变化仍用旧 pipeline。

- [ ] **Step 3: 写最小实现**

TrianglePass 提供 `RecreatePipeline(ColorFormat)`，先创建新 pipeline，成功后交换并销毁旧对象；失败保留结构化错误并让 Renderer 不进入 Active。extent 变化只依赖动态 viewport/scissor，不重建 pipeline。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.pipeline-recreate`
Expected: 同 format 零重建、变 format 一次重建、失败不 Draw 通过。

- [ ] **Step 5: 更新 2.3 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-15-handle-swapchain-resize/tasks.md
git commit -m "feat: rebuild pipeline on swapchain format change"
```

### Task 6: 交互 smoke 与门禁

**Files:** Create resize smoke driver; Modify CMake/`tasks.md`.

- [ ] **Step 1: 写自动交互序列**

测试程序以窗口 API 执行 800×600→1280×720→最小化(0×0)→恢复 640×480→关闭；每阶段等待有限事件/帧，记录状态与 diagnostics，timeout 45 秒。

- [ ] **Step 2: 验证接线前 RED**

Run: `ctest --preset windows-msvc-debug -R application.resize-smoke --output-on-failure`
Expected: FAIL，至少一个阶段不能恢复。

- [ ] **Step 3: 注册 smoke 标签**

标签 `integration;gpu;smoke`；成功要求恢复后至少 3 帧 Draw、退出码 0、Validation error=0。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -R renderer.; ctest --preset windows-msvc-debug -R application.resize-smoke; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-15-handle-swapchain-resize --type change --strict --json --no-interactive`
Expected: Fake 状态机、真实交互、Release、strict 全通过。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add Core/Renderer Sample Tests openspec/changes/p1-15-handle-swapchain-resize/tasks.md
git commit -m "test: verify swapchain resize recovery"
```

## 完成门禁

Requirement 映射：触发重建→Task 1/2；零尺寸→Task 3；安全顺序→Task 4；继续渲染→Task 5/6。OpenSpec verify 通过后归档。
