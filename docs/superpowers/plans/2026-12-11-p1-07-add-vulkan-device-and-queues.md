# P1.C07 Vulkan Device and Queues Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 确定性选择满足 Vulkan 1.3 MVP 条件的物理设备，并创建逻辑设备、Graphics Queue 与 Present Queue 的 RHI 包装。

**Architecture:** 设备能力收集、过滤、评分和 Queue 规划是纯函数；原生创建集中在 Vulkan Private。Queue wrapper 非拥有，Device owner 负责同步和失效。

**Tech Stack:** C++17、Vulkan 1.3、VK_KHR_swapchain、dynamicRendering、CMake/CTest。

---

## 文件结构

- 前置：P1.C06 已验证归档。
- 创建：`Core/Backends/Vulkan/Private/{PhysicalDeviceInfo,DeviceSelector,QueuePlanner,VulkanDevice,VulkanQueue}.h/.cpp`。
- 创建：`Tests/Backends/Vulkan/{DeviceSelector,QueuePlanner,DeviceLifecycle}Tests.cpp`、`VulkanDeviceSmoke.cpp`。
- 修改：RHI capability/device/queue interfaces、Backend factory、CMake、`tasks.md`。

### Task 1: 设备适用性与拒绝原因

**Files:** Create selector files/tests; Modify capability types.

- [ ] **Step 1: 写表格失败测试**

```cpp
SP_TEST(selector_rejects_each_missing_requirement) {
    auto base = CapableDiscreteGpu();
    for (auto mutation : {MissingApi13, MissingSwapchain, MissingDynamicRendering, MissingGraphics, MissingPresent}) {
        auto result = Evaluate(mutation(base));
        SP_CHECK(!result.suitable && !result.reasons.empty());
    }
}
SP_TEST(no_device_error_lists_every_candidate) {
    auto result = SelectDevice({NamedMissing("A"), NamedMissing("B")});
    SP_CHECK(!result && Contains(result.ErrorValue().message, {"A","B"}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.device-selector`
Expected: FAIL，selector 不存在。

- [ ] **Step 3: 写最小实现**

`PhysicalDeviceInfo` 保存 apiVersion、extensions、dynamicRendering、queue families、surface support、type、localMemoryBytes、stableId；`Evaluate` 按五项必需条件追加明确 reason；`SelectDevice` 汇总 `name: reasons` 并返回 `NoSuitableDevice`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.device-selector`
Expected: 每一拒绝原因与汇总文本通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Foundation Core/Backends/Vulkan Core/RHI Tests/Backends/Vulkan openspec/changes/p1-07-add-vulkan-device-and-queues/tasks.md
git commit -m "feat: filter vulkan device candidates"
```

### Task 2: 确定性评分和 tie-break

**Files:** Modify selector; Modify tests.

- [ ] **Step 1: 写重排输入稳定测试**

```cpp
SP_TEST(selector_is_stable_when_enumeration_order_changes) {
    auto a=CapableGpu("A",100,9); auto b=CapableGpu("B",100,3);
    SP_CHECK(SelectDevice({a,b}).Value().stableId == 3);
    SP_CHECK(SelectDevice({b,a}).Value().stableId == 3);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.device-selector`
Expected: FAIL，当前选择依赖枚举顺序。

- [ ] **Step 3: 写最小评分**

过滤后按 `(deviceTypeScore, localMemoryBytes, optionalFeatureCount)` 降序，`stableId` 升序；离散 GPU 分高于集成 GPU，不断言具体机器名称。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.device-selector`
Expected: 多候选及重排测试稳定通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-07-add-vulkan-device-and-queues/tasks.md
git commit -m "feat: deterministically rank vulkan devices"
```

### Task 3: Queue Family 规划

**Files:** Create queue planner files/tests.

- [ ] **Step 1: 写共享/分离 family 测试**

```cpp
SP_TEST(queue_plan_deduplicates_shared_family) {
    auto p=PlanQueues({Family(2,true,true)}).Value(); SP_CHECK(p.uniqueFamilies==std::vector<uint32_t>{2});
}
SP_TEST(queue_plan_keeps_split_families) {
    auto p=PlanQueues({Family(1,true,false),Family(4,false,true)}).Value();
    SP_CHECK(p.graphicsFamily==1 && p.presentFamily==4 && p.uniqueFamilies.size()==2);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.queue-planner`
Expected: FAIL，planner 不存在。

- [ ] **Step 3: 写最小实现**

优先选同时支持 graphics/present 的最低 index；否则分别选最低 index；用有序 vector 去重生成 `VkDeviceQueueCreateInfo`，每 family 只请求一个 queue、priority=1.0。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.queue-planner`
Expected: shared/split/缺失 family 用例通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-07-add-vulkan-device-and-queues/tasks.md
git commit -m "feat: plan vulkan graphics and present queues"
```

### Task 4: Logical Device 与 RHI Queue

**Files:** Create device/queue implementation and lifecycle tests; Modify RHI interfaces.

- [ ] **Step 1: 写创建参数和错误上下文测试**

```cpp
SP_TEST(device_enables_swapchain_and_dynamic_rendering) {
    FakeDeviceApi api; auto d=VulkanDevice::Create(api, CapableGpu(), SharedQueuePlan());
    SP_CHECK(d && api.enabledExtensions==Strings({VK_KHR_SWAPCHAIN_EXTENSION_NAME}));
    SP_CHECK(api.dynamicRenderingEnabled);
}
SP_TEST(device_failure_keeps_vk_result_context) {
    FakeDeviceApi api; api.createResult=VK_ERROR_INITIALIZATION_FAILED;
    auto d=VulkanDevice::Create(api, CapableGpu(), SharedQueuePlan());
    SP_CHECK(!d && d.ErrorValue().context.find("vkCreateDevice")!=std::string::npos);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.device-lifecycle`
Expected: FAIL，Device owner 不存在。

- [ ] **Step 3: 写最小实现**

创建 info 启用 swapchain 和 `VkPhysicalDeviceDynamicRenderingFeatures.dynamicRendering=VK_TRUE`；取 graphics/present VkQueue，包装为带 owner generation 的 `IQueue`。Device 析构前 `vkDeviceWaitIdle`，标记 queue invalid，再 `vkDestroyDevice`；失效 queue 操作返回 `InvalidState`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.device-lifecycle`
Expected: 创建、错误、共享/分离 wrapper 和 WaitIdle→Destroy 顺序通过。

- [ ] **Step 5: 更新 2.2/3.1 并提交**

```powershell
git add Core/RHI Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-07-add-vulkan-device-and-queues/tasks.md
git commit -m "feat: create vulkan device and queues"
```

### Task 5: 本机 Device/Queue 集成

**Files:** Create `VulkanDeviceSmoke.cpp`; Modify tests CMake and `tasks.md`.

- [ ] **Step 1: 写 smoke**

真实 Backend 创建窗口/Surface，枚举候选，创建 Device/Queues，输出所选设备名，随后逆序销毁；diagnostics error count 非零则退出 4。

- [ ] **Step 2: 验证接线前 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.device-smoke`
Expected: FAIL 或测试未注册。

- [ ] **Step 3: 注册 `integration;gpu;smoke` 与 30 秒超时**

测试只断言存在满足条件的设备与 queue，不固定 GPU 名称；环境缺失必须明确失败而不是跳过单元测试。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; ctest --preset windows-msvc-debug -R vulkan.device-smoke; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-07-add-vulkan-device-and-queues --type change --strict --json --no-interactive`
Expected: 全部通过，Validation error=0。

- [ ] **Step 5: 更新 3.2 并提交**

```powershell
git add Core Tests openspec/changes/p1-07-add-vulkan-device-and-queues/tasks.md
git commit -m "test: verify vulkan device and queues"
```

## 完成门禁

Requirement 映射：适用性→Task 1/2；Queue family→Task 3；Logical Device→Task 4；生命周期→Task 4/5。OpenSpec verify 通过后归档。
