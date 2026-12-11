# P1.C09 Vulkan Command Submission Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 为 Fake/Vulkan RHI 建立 Command List 状态机、二进制 Semaphore、Fence 和 Graphics Queue Submit。

**Architecture:** 公共层先验证所有状态与 owner，再进入 Backend；Fake 与 Vulkan 共享契约测试。Pending 命令在关联 Fence 完成前不可 reset/destroy。

**Tech Stack:** C++17、Vulkan Command Pool/Buffer、Fence、Semaphore、CMake/CTest。

---

## 文件结构

- 前置：P1.C07 已验证归档。
- 创建：RHI `CommandList.h`、`Synchronization.h`、`QueueSubmit.h`；Fake command/sync 实现；Vulkan `VulkanCommandPool/List/Fence/Semaphore`。
- 创建：`Tests/RHI/CommandContractTests.cpp`、`QueueSubmitValidationTests.cpp`、Vulkan lifecycle tests、`VulkanCommandSubmitSmoke.cpp`。
- 修改：Device/Queue、CMake、`tasks.md`。

### Task 1: Command List 状态机契约

**Files:** Create RHI command header/Fake implementation/tests.

- [ ] **Step 1: 写合法/非法转换测试**

```cpp
SP_TEST(command_list_follows_reset_begin_end_submit) {
    auto c=FakeDevice().CreateCommandList().Value();
    SP_CHECK(c->Reset() && c->Begin() && c->End());
    SP_CHECK(c->State()==CommandListState::Executable);
}
SP_TEST(command_list_rejects_duplicate_begin) {
    auto c=RecordingCommandList(); auto r=c->Begin();
    SP_CHECK(!r && r.ErrorValue().code==ErrorCode::InvalidState);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.command-contract`
Expected: FAIL，接口/状态不存在。

- [ ] **Step 3: 写最小状态机**

定义 `Initial, Recording, Executable, Pending`；Reset 允许 Initial/Executable-complete，Begin 仅 Initial，End 仅 Recording，Submit 仅 Executable。非法转换不调用 Backend hook，返回 `InvalidState`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.command-contract`
Expected: 全部合法/非法表格用例通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Core/RHI Tests/Fakes/RHI Tests/RHI openspec/changes/p1-09-add-vulkan-command-submission/tasks.md
git commit -m "feat: define rhi command list states"
```

### Task 2: QueueSubmitDesc 校验

**Files:** Create submit header/tests; Modify Queue/Fake.

- [ ] **Step 1: 写无效提交测试**

```cpp
SP_TEST(submit_rejects_recording_list) { SP_CHECK(FailsInvalidState(Queue().Submit({RecordingList()}, {}, {}, Fence()))); }
SP_TEST(submit_rejects_foreign_sync) { SP_CHECK(FailsInvalidHandle(DeviceAQueue().Submit({ExecutableA()}, {SemaphoreB()}, {}, FenceA()))); }
SP_TEST(submit_rejects_empty_batch) { SP_CHECK(FailsInvalidArgument(Queue().Submit({}, {}, {}, Fence()))); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.queue-submit-validation`
Expected: FAIL，SubmitDesc 未实现。

- [ ] **Step 3: 写最小校验**

`QueueSubmitDesc` 保存 command list/wait/signal 的 `span` 和 completion Fence；要求至少一个 command、全部同 owner、command=Executable、Fence 未 signaled/未 pending、同步对象有效；失败零 Backend calls。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.queue-submit-validation`
Expected: 三个失败和合法提交通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core/RHI Tests openspec/changes/p1-09-add-vulkan-command-submission/tasks.md
git commit -m "feat: validate rhi queue submissions"
```

### Task 3: Vulkan Command Pool/List RAII

**Files:** Create Vulkan command files/lifecycle tests.

- [ ] **Step 1: 写原生调用与清理测试**

```cpp
SP_TEST(vulkan_command_list_forwards_legal_transitions) {
    FakeCommandApi api; auto c=MakeCommandList(api); c->Reset(); c->Begin(); c->End();
    SP_CHECK(api.events==Strings({"ResetPool","BeginBuffer","EndBuffer"}));
}
SP_TEST(pool_destroys_buffers_before_pool) {
    FakeCommandApi api; { auto pool=MakePoolWithList(api); }
    SP_CHECK(api.events.back()=="DestroyPool");
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.command-lifecycle`
Expected: FAIL，Vulkan 实现不存在。

- [ ] **Step 3: 写最小实现**

为 graphics family 创建 `VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT` pool，分配 primary buffer；Reset/Begin/End 映射 VkResult；pool owner 在无 Pending list 时释放 buffers 再销毁 pool，Pending 时返回/记录 `ResourceInUse`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.command-lifecycle`
Expected: 调用、错误传播和销毁顺序通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-09-add-vulkan-command-submission/tasks.md
git commit -m "feat: implement vulkan command lists"
```

### Task 4: Semaphore 与 Fence

**Files:** Create Vulkan sync files/tests; Modify RHI sync/Fake.

- [ ] **Step 1: 写 wait/status/reset 测试**

```cpp
SP_TEST(fence_maps_timeout_without_invalidating) {
    FakeSyncApi api; api.waitResult=VK_TIMEOUT; auto f=MakeFence(api);
    SP_CHECK(f->Wait(100)==FenceWaitStatus::Timeout && f->IsValid());
}
SP_TEST(fence_reset_requires_signaled_or_complete) { SP_CHECK(!PendingFence().Reset()); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.synchronization`
Expected: FAIL，同步对象不存在。

- [ ] **Step 3: 写最小实现**

Semaphore 仅 RAII handle；Fence 提供 `Wait(uint64_t timeoutNs)`、`IsSignaled()`、`Reset()`，VK_SUCCESS/VK_TIMEOUT 映射稳定状态，其他结果为 Error。销毁前若 pending，先由 Device shutdown 同步或报告 ResourceInUse。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.synchronization`
Expected: success/timeout/not-ready/reset/单次销毁通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Core/RHI Core/Backends/Vulkan Tests openspec/changes/p1-09-add-vulkan-command-submission/tasks.md
git commit -m "feat: add vulkan fence and semaphore"
```

### Task 5: Graphics Queue Submit 与 Pending 回收

**Files:** Modify VulkanQueue/Fake Queue; Create submit tests.

- [ ] **Step 1: 写 pending 保护测试**

```cpp
SP_TEST(submit_marks_command_pending_until_fence_completes) {
    auto x=MakeExecutableSubmission(); SP_CHECK(x.queue.Submit(x.desc));
    SP_CHECK(x.command.State()==CommandListState::Pending && !x.command.Reset());
    x.api.SignalFence(); SP_CHECK(x.fence.Wait(MaxTimeout)==FenceWaitStatus::Success);
    SP_CHECK(x.command.Reset());
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.queue-submit`
Expected: FAIL，Pending 未连接 Fence。

- [ ] **Step 3: 写最小实现**

构建 `VkSubmitInfo` 的 wait semaphores、`VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT`、command buffers、signal semaphores；成功后 command/fence 互相关联并变 Pending；Fence 成功观察后解除关联并恢复 Executable。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R "(rhi.command-contract|vulkan.queue-submit)"`
Expected: Fake/Vulkan 契约与 pending 回收通过。

- [ ] **Step 5: 更新 2.3 并提交**

```powershell
git add Core Tests openspec/changes/p1-09-add-vulkan-command-submission/tasks.md
git commit -m "feat: submit vulkan command buffers safely"
```

### Task 6: 空命令真实提交与门禁

**Files:** Create smoke; Modify CMake/`tasks.md`.

- [ ] **Step 1: 写 smoke**

创建 Backend/Device/CommandList/Semaphore/Fence；Reset→Begin→End→Submit→Wait(5s)，要求 Success 和 Validation error=0，然后 WaitIdle 关闭。

- [ ] **Step 2: 验证接线前 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.command-submit-smoke`
Expected: FAIL 或测试未注册。

- [ ] **Step 3: 注册测试**

标签 `integration;gpu;smoke`，timeout 30；同一 `CommandContractTests` 以 factory 参数分别实例化 Fake/Vulkan 可比较路径。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; ctest --preset windows-msvc-debug -R vulkan.command-submit-smoke; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-09-add-vulkan-command-submission --type change --strict --json --no-interactive`
Expected: 全部通过、Validation error=0。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add Core Tests openspec/changes/p1-09-add-vulkan-command-submission/tasks.md
git commit -m "test: verify vulkan command submission"
```

## 完成门禁

Requirement 映射：状态机→Task 1/3；Submit→Task 2/5；Fence→Task 4；安全回收→Task 5/6。OpenSpec verify 通过后归档。
