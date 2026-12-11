# P1.C13 Renderer Frame Lifecycle Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 建立可由 Fake RHI 验证的双帧 Renderer，统一 Acquire、记录、Submit、Present 和可恢复状态。

**Architecture:** `sparrow_renderer` 只依赖 Foundation/RHI；两个 `FrameContext` 各有 Command List、两个 Semaphore 与 Fence。`BeginFrame` 返回不可复制 `FrameToken`，`EndFrame` 消费 token；具体 pass 在上层编码。

**Tech Stack:** C++17、RHI/Fake、Vulkan Dynamic Rendering、CMake/CTest。

---

## 文件结构

- 前置：P1.C08、P1.C09 已验证归档。
- 创建：`Core/Renderer/CMakeLists.txt`、Public `FrameStatus.h`、`FrameToken.h`、`Renderer.h`，Private `FrameContext.h`、`Renderer.cpp`。
- 创建：`Tests/Renderer/{FrameState,FrameToken,BeginFrame,EndFrame,FailureRecovery}Tests.cpp`、`VulkanEmptyFrameSmoke.cpp`。
- 修改：根/Tests CMake、`tasks.md`。

### Task 1: Renderer target 与 BeginFrame 重入

**Files:** Create target/public interfaces/state tests; Modify CMake.

- [ ] **Step 1: 写重入失败测试**

```cpp
SP_TEST(renderer_rejects_begin_frame_reentry) {
    auto r=MakeFakeRenderer(); auto first=r.BeginFrame(); SP_CHECK(first && first.Value().token.has_value());
    auto second=r.BeginFrame(); SP_CHECK(!second && second.ErrorValue().code==ErrorCode::InvalidFrameState);
    SP_CHECK(r.FakeEvents().Count("Acquire")==1);
}
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --preset windows-msvc --fresh; cmake --build --preset windows-msvc-debug --target sparrow_renderer_tests`
Expected: FAIL，Renderer target/API 不存在。

- [ ] **Step 3: 写最小接口**

定义 `FrameStatus { Ready, Rendered, Paused, NeedsRecreate }` 与 `BeginFrameResult{FrameStatus status; std::optional<FrameToken> token}`；`Renderer::BeginFrame()->Result<BeginFrameResult>`、`EndFrame(FrameToken&&, EncodeFn)->Result<FrameStatus>`；内部 `Idle/FrameOpen/Failed`，非 Idle Begin 直接 `InvalidFrameState`。只有 `Ready` 携带 token。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.frame-state`
Expected: 首次 Begin 可进入、重入不 Acquire。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add CMakeLists.txt Core/Renderer Tests/Renderer openspec/changes/p1-13-add-renderer-frame-lifecycle/tasks.md
git commit -m "feat: establish renderer frame state"
```

### Task 2: 双 FrameContext 与 generation token

**Files:** Create token/context implementation/tests.

- [ ] **Step 1: 写移动、消费、过期 token 测试**

```cpp
SP_TEST(frame_token_is_move_only_and_single_use) {
    static_assert(!std::is_copy_constructible_v<FrameToken>);
    auto token=renderer.BeginFrame().Value().TakeToken(); auto moved=std::move(token);
    SP_CHECK(!token.IsValid() && moved.IsValid());
    SP_CHECK(renderer.EndFrame(std::move(moved),NoCommands()));
    SP_CHECK(!moved.IsValid());
}
SP_TEST(stale_generation_is_rejected) { SP_CHECK(FailsInvalidFrame(renderer.EndFrame(MakeStaleToken(),NoCommands()))); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.frame-token`
Expected: FAIL，token 尚无 generation/消费规则。

- [ ] **Step 3: 写最小实现**

创建固定 `std::array<FrameContext,2>`；token 保存 renderer id、context index、image index、generation 和 CommandList 引用，禁复制可移动；EndFrame 先校验全部字段，消费时 token 清零，每次成功/安全取消 generation++。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.frame-token`
Expected: move/single-use/stale/foreign token 通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-13-add-renderer-frame-lifecycle/tasks.md
git commit -m "feat: guard renderer frame tokens"
```

### Task 3: BeginFrame 固定顺序

**Files:** Modify Renderer; Create BeginFrame tests.

- [ ] **Step 1: 写 Fake 顺序测试**

```cpp
SP_TEST(begin_frame_waits_then_acquires_and_begins) {
    auto r=MakeFakeRenderer(); auto start=r.BeginFrame(); SP_CHECK(start && start.Value().status==FrameStatus::Ready && start.Value().token.has_value());
    SP_CHECK(r.Events()==Strings({"FenceWait","FenceReset","Acquire","CommandReset","CommandBegin"}));
}
SP_TEST(acquire_out_of_date_records_no_command) { auto r=MakeRendererWithAcquire(OutOfDate); auto x=r.BeginFrame(); SP_CHECK(x && x.Value().status==FrameStatus::NeedsRecreate && !x.Value().token && r.Events().Count("CommandBegin")==0); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.begin-frame`
Expected: FAIL，顺序未实现。

- [ ] **Step 3: 写最小编排**

对当前 context：Wait fence→Reset fence→Acquire(imageAvailable)；Success/Suboptimal 才 Reset/Begin command 并返回 `Ready+token`；OutOfDate 返回 `NeedsRecreate+null token`，不打开帧；Timeout/Backend error 保持同步对象可诊断状态。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.begin-frame`
Expected: 顺序、OutOfDate、Wait failure、Begin failure 通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-13-add-renderer-frame-lifecycle/tasks.md
git commit -m "feat: orchestrate renderer begin frame"
```

### Task 4: EndFrame 编码、提交和 Present

**Files:** Modify Renderer; Create EndFrame tests.

- [ ] **Step 1: 写完整顺序和同步连接测试**

```cpp
SP_TEST(end_frame_encodes_ends_submits_and_presents) {
    auto r=MakeFakeRenderer(); auto t=r.BeginFrame().Value().TakeToken(); auto status=r.EndFrame(std::move(t),RecordMarker());
    SP_CHECK(status.Value()==FrameStatus::Rendered);
    SP_CHECK(r.Events().EndsWith(Strings({"Encode","CommandEnd","Submit:wait=imageAvailable:signal=renderFinished:fence=frameFence","Present:wait=renderFinished"})));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.end-frame`
Expected: FAIL，EndFrame 未编排。

- [ ] **Step 3: 写最小实现**

执行 EncodeFn(CommandList,imageIndex)，成功后 End；Submit 等 imageAvailable、信号 renderFinished、完成 frame fence；Present 等 renderFinished。Success→Rendered 并 context index=(index+1)%2；Suboptimal→NeedsRecreate 但帧计数增加。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.end-frame`
Expected: 正常和 Present Suboptimal 顺序/状态通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-13-add-renderer-frame-lifecycle/tasks.md
git commit -m "feat: submit and present renderer frames"
```

### Task 5: 故障注入与状态一致性

**Files:** Create recovery tests; Modify Renderer/Fake.

- [ ] **Step 1: 写阶段表格测试**

```cpp
SP_TEST(frame_failures_never_leave_frame_open) {
    for (auto op : {AcquireOp,BeginOp,EncodeOp,EndOp,SubmitOp,PresentOp}) {
        auto r=MakeRendererFailing(op); auto result=RunOneFrame(r);
        SP_CHECK(!result && !r.HasOpenFrame());
        SP_CHECK(r.CanRetryOrIsFailed());
    }
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.failure-recovery`
Expected: 至少一个阶段留下 FrameOpen 或错误同步复用。

- [ ] **Step 3: 写最小恢复规则**

Acquire OutOfDate→Idle/NeedsRecreate；Begin/Encode/End 在未 Submit 时取消 token 并回 Idle；Submit 不确定失败→Failed；Present OutOfDate→Idle/NeedsRecreate；Failed 拒绝后续 Begin。不得 reset 可能 pending 的 Fence/Command。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.failure-recovery`
Expected: 六阶段和重试/关闭断言通过。

- [ ] **Step 5: 更新 2.3 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-13-add-renderer-frame-lifecycle/tasks.md
git commit -m "test: harden renderer frame recovery"
```

### Task 6: Vulkan 空帧与门禁

**Files:** Create smoke; Modify CMake/`tasks.md`.

- [ ] **Step 1: 写空帧 smoke**

真实窗口/Backend/Swapchain/Renderer 连续执行 3 帧；encode callback 仅 BeginRendering(clear)→EndRendering；OutOfDate 在本 change 返回明确失败，Validation error 非零退出。

- [ ] **Step 2: 验证接线前 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.vulkan-empty-frame-smoke`
Expected: FAIL 或未注册。

- [ ] **Step 3: 注册环境测试**

链接 `sparrow::renderer` 和 Backend composition target，标签 `integration;gpu;smoke`、timeout 30；Renderer target 本身不得链接具体 Backend。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -R renderer.; ctest --preset windows-msvc-debug -R renderer.vulkan-empty-frame-smoke; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-13-add-renderer-frame-lifecycle --type change --strict --json --no-interactive`
Expected: Fake/Vulkan、Validation=0、Release、strict 全通过。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add Core/Renderer Tests openspec/changes/p1-13-add-renderer-frame-lifecycle/tasks.md
git commit -m "test: verify renderer frame lifecycle"
```

## 完成门禁

Requirement 映射：调用顺序→Task 1/3/4；同步→Task 2/3/4；可恢复状态→Task 3/4；失败一致→Task 5/6。OpenSpec verify 通过后归档。
