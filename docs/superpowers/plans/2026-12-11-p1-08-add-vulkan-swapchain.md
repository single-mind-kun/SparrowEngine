# P1.C08 Vulkan Swapchain Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 创建 Vulkan Swapchain、交换图像视图以及后端无关的 Acquire/Present 状态映射。

**Architecture:** Surface 配置选择是纯函数；`VulkanSwapchain` 拥有 VkSwapchainKHR 和 ImageView，不拥有交换图像。C08 只报告 Suboptimal/OutOfDate，不自动重建。

**Tech Stack:** C++17、Vulkan Swapchain、RHI、CMake/CTest。

---

## 文件结构

- 前置：P1.C07 已验证归档。
- 创建：RHI `Swapchain.h`；Vulkan Private `SwapchainSelector.h/.cpp`、`VulkanSwapchain.h/.cpp`；tests `SwapchainSelectorTests.cpp`、`SwapchainLifecycleTests.cpp`、`SwapchainStatusTests.cpp`、`VulkanSwapchainSmoke.cpp`。
- 修改：Device/Queue interfaces、CMake、`tasks.md`。

### Task 1: 确定性 Surface 配置选择

**Files:** Create selector/tests; Create/Modify RHI swapchain descriptions.

- [ ] **Step 1: 写表格测试**

```cpp
SP_TEST(selector_prefers_bgra_srgb_mailbox_and_clamps_extent) {
    auto c=Capabilities(2,3,Extent2D{64,64},Extent2D{1920,1080});
    auto s=SelectSwapchain(c,{Rgba8, Bgra8Srgb},{Fifo,Mailbox},Extent2D{4000,10});
    SP_CHECK(s.format==Bgra8Srgb && s.presentMode==Mailbox);
    SP_CHECK((s.extent==Extent2D{1920,64}) && s.imageCount==3);
}
SP_TEST(selector_falls_back_to_fifo) { SP_CHECK(SelectSwapchain(DefaultCaps(),{Rgba8},{Fifo},Extent2D{800,600}).presentMode==Fifo); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-selector`
Expected: FAIL，selector 不存在。

- [ ] **Step 3: 写最小实现**

在 RHI `Types.h` 定义后端无关 `ColorFormat { Unknown, Bgra8Srgb, Bgra8Unorm, Rgba8Srgb, Rgba8Unorm }`。优先 BGRA8 SRGB、再第一个支持格式；优先 Mailbox、强制 Fifo fallback；currentExtent 固定时直接采用，否则 clamp framebuffer；imageCount=min+1 且受非零 max 限制。返回最终 `SwapchainDesc` 给 RHI。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-selector`
Expected: 格式、模式、extent、image count 参数化用例通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Core/RHI Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-08-add-vulkan-swapchain/tasks.md
git commit -m "feat: select deterministic swapchain config"
```

### Task 2: Queue sharing mode

**Files:** Modify selector/tests.

- [ ] **Step 1: 写共享/分离测试**

```cpp
SP_TEST(shared_family_uses_exclusive) { SP_CHECK(SelectSharing(2,2).mode==VK_SHARING_MODE_EXCLUSIVE); }
SP_TEST(split_families_use_concurrent_once_each) {
    auto s=SelectSharing(4,1); SP_CHECK(s.mode==VK_SHARING_MODE_CONCURRENT && s.indices==std::vector<uint32_t>({1,4}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-selector`
Expected: FAIL，sharing 仍未选择。

- [ ] **Step 3: 写最小实现**

family 相同使用 EXCLUSIVE、index count 0；不同使用 CONCURRENT，并按升序只列两个唯一 family。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-selector`
Expected: sharing 用例通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-08-add-vulkan-swapchain/tasks.md
git commit -m "feat: configure swapchain queue sharing"
```

### Task 3: Swapchain/ImageView RAII

**Files:** Create `VulkanSwapchain.h/.cpp`, lifecycle tests; Modify RHI Device.

- [ ] **Step 1: 写实际 image 数量和部分失败清理测试**

```cpp
SP_TEST(swapchain_creates_view_for_every_returned_image) {
    FakeSwapchainApi api; api.images={I(1),I(2),I(3)}; auto s=VulkanSwapchain::Create(api,ValidCreate());
    SP_CHECK(s && s.Value().ImageCount()==3 && api.createViewCalls==3);
}
SP_TEST(view_failure_cleans_previous_views_then_swapchain) {
    FakeSwapchainApi api; api.failViewIndex=1; SP_CHECK(!VulkanSwapchain::Create(api,ValidCreate()));
    SP_CHECK(api.events==Strings({"CreateSwapchain","CreateView0","CreateView1","DestroyView0","DestroySwapchain"}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-lifecycle`
Expected: FAIL，owner 不存在。

- [ ] **Step 3: 写最小实现**

创建 swapchain 后两阶段查询实际 image vector；逐个创建 2D color ImageView。失败时逆序销毁已建 views 再销毁 swapchain；正常析构相同顺序，VkImage 从不 destroy。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-lifecycle`
Expected: 数量、格式、失败清理和单次销毁通过。

- [ ] **Step 5: 更新 2.1/2.2 并提交**

```powershell
git add Core/RHI Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-08-add-vulkan-swapchain/tasks.md
git commit -m "feat: own vulkan swapchain image views"
```

### Task 4: Acquire/Present 状态映射

**Files:** Create status tests; Modify RHI Swapchain/Queue and Vulkan implementation.

- [ ] **Step 1: 写 VkResult 映射测试**

```cpp
SP_TEST(acquire_out_of_date_has_no_image) {
    FakeSwapchainApi api; api.acquireResult=VK_ERROR_OUT_OF_DATE_KHR;
    auto r=swapchain.Acquire(api,semaphore); SP_CHECK(r.status==AcquireStatus::OutOfDate && !r.imageIndex);
}
SP_TEST(present_suboptimal_is_recoverable) {
    FakeSwapchainApi api; api.presentResult=VK_SUBOPTIMAL_KHR;
    SP_CHECK(queue.Present(api,swapchain,0,semaphore)==PresentStatus::Suboptimal);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-status`
Expected: FAIL，状态未映射。

- [ ] **Step 3: 写最小实现**

定义 `Success/Suboptimal/OutOfDate/Error`；Acquire 仅 Success/Suboptimal 携带范围内 index；Present 使用 present queue 和一个完成 semaphore。其他 VkResult 返回带函数名/VkResult 的结构化 Error。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-status`
Expected: 四类状态与越界保护通过。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add Core/RHI Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-08-add-vulkan-swapchain/tasks.md
git commit -m "feat: map swapchain acquire and present status"
```

### Task 5: 本机 acquire/present smoke 与门禁

**Files:** Create smoke; Modify CMake/`tasks.md`.

- [ ] **Step 1: 写 smoke 入口**

创建窗口→Backend→Device→Swapchain；创建临时 semaphore，Acquire 一张图并 Present（允许 Success/Suboptimal），随后 WaitIdle 和逆序销毁；Validation error 非零退出 5。

- [ ] **Step 2: 验证接线前 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.swapchain-smoke`
Expected: FAIL 或测试未注册。

- [ ] **Step 3: 注册环境要求**

CTest 标签 `integration;gpu;smoke`，timeout 30；OutOfDate 在窗口刚创建时返回诊断性失败，C08 不重建。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; ctest --preset windows-msvc-debug -R vulkan.swapchain-smoke; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-08-add-vulkan-swapchain --type change --strict --json --no-interactive`
Expected: 全部通过且 Validation error=0。

- [ ] **Step 5: 更新 3.2 并提交**

```powershell
git add Core Tests openspec/changes/p1-08-add-vulkan-swapchain/tasks.md
git commit -m "test: verify vulkan swapchain presentation"
```

## 完成门禁

Requirement 映射：配置→Task 1/2；ImageView→Task 3；Acquire→Task 4；Present→Task 4/5。OpenSpec verify 通过后归档。
