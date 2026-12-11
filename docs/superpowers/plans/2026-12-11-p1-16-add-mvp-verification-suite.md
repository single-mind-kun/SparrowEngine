# P1.C16 MVP Verification Suite Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 建立分层 CTest、架构门禁、固定帧 Sandbox、Validation 错误失败传播和一键 Phase 1 验证入口。

**Architecture:** CPU 门禁与窗口/GPU 门禁严格分离；静态扫描加独立 consumer 双证据检查边界。PowerShell 聚合脚本按阶段 fail-fast，并保留每个命令输出。

**Tech Stack:** CMake/CTest、PowerShell、C++17、Vulkan Validation、OpenSpec。

---

## 文件结构

- 前置：P1.C15 已验证归档。
- 创建：`cmake/SparrowTesting.cmake`、`Tests/CMake/{CheckModuleBoundaries,RunExpectedArchitectureFailure}.cmake`、违规 fixtures、`Tests/Applications/SandboxArgumentTests.cpp`、`Tests/Backends/Vulkan/ValidationGateTests.cpp`、`scripts/verify-phase1.ps1`、`docs/testing/phase-1-verification.md`。
- 修改：全部测试 CMake、Sandbox args/exit codes、Vulkan diagnostics、`tasks.md`。

### Task 1: 统一 CTest 标签

**Files:** Create testing helper; Modify all test CMake registrations.

- [ ] **Step 1: 写标签审计失败脚本**

脚本读取 `ctest --show-only=json-v1`，要求每个 test 至少一个主标签；带 `gpu` 必须同时 `integration`，带 `unit/architecture/contract` 不得带 `gpu`。现状不一致应失败。

- [ ] **Step 2: 验证 RED**

Run: `cmake -DBUILD_DIR=build/windows-msvc -DCONFIG=Debug -P Tests/CMake/CheckTestLabels.cmake`
Expected: FAIL，列出缺失/冲突测试名。

- [ ] **Step 3: 写最小 helper/迁移**

提供 `sparrow_add_test(NAME TARGET LABELS ...)`，拒绝空标签；把纯逻辑标为 `unit`，共享后端行为标为 `contract;unit`，扫描标为 `architecture`，窗口标为 `integration`，Vulkan 标为 `integration;gpu`，端到端加 `smoke`。

- [ ] **Step 4: 验证 GREEN 与 CPU 隔离**

Run: `cmake --preset windows-msvc --fresh; cmake -DBUILD_DIR=build/windows-msvc -DCONFIG=Debug -P Tests/CMake/CheckTestLabels.cmake; ctest --preset windows-msvc-debug -L "unit|contract|architecture" -LE "gpu|integration"`
Expected: 审计和 CPU 测试通过，日志不创建窗口/Vulkan Device。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add cmake Tests openspec/changes/p1-16-add-mvp-verification-suite/tasks.md
git commit -m "test: normalize phase one test labels"
```

### Task 2: 架构扫描和故意违规证明

**Files:** Create boundary script, fixtures, public consumers; Modify CMake.

- [ ] **Step 1: 写违规 fixtures**

`Tests/Fixtures/Architecture/BadRhiHeader.h` 包含 `<vulkan/vulkan.h>`；`BadApplication.cpp` 包含 `SpVKDevice.h` 并写 `dynamic_cast`。expected-failure runner 对两个 fixture 必须观察到扫描失败。

- [ ] **Step 2: 验证门禁能失败**

Run: `cmake -P Tests/CMake/RunExpectedArchitectureFailure.cmake`
Expected: runner exit 0，并证明内部两次扫描非零且报告具体文件/行。

- [ ] **Step 3: 写生产目录门禁**

扫描 `Core/RHI/Public`、`Core/Renderer/Public`、`Platform/Public/Sparrow`、`Sample/SandBox`，禁止 Vulkan include/`Vk[A-Z]`/具体 Backend include/dynamic_cast；允许列表只包含 Backend Public 注册头。另为 Foundation/Platform/RHI/Renderer 各编译一个独立 consumer。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -L architecture --output-on-failure`
Expected: expected-failure 证明和真实目录/consumer 全通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Tests openspec/changes/p1-16-add-mvp-verification-suite/tasks.md
git commit -m "test: enforce rendering module boundaries"
```

### Task 3: `--frames N`、超时与确定退出码

**Files:** Modify Sandbox Main/args; Create argument tests and CTest smoke definitions.

- [ ] **Step 1: 写解析/退出条件测试**

```cpp
SP_TEST(frames_argument_requires_positive_integer) { SP_CHECK(ParseArgs({"app","--frames","300"}).Value().frameLimit==300); SP_CHECK(!ParseArgs({"app","--frames","0"})); }
SP_TEST(frame_counter_counts_presented_or_recoverable_iterations_by_contract) { FrameLimiter l(3); l.OnRendered(); l.OnPaused(); l.OnRendered(); SP_CHECK(!l.Done()); l.OnRendered(); SP_CHECK(l.Done()); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R application.sandbox-arguments`
Expected: FAIL，解析器/limiter 不存在。

- [ ] **Step 3: 写最小实现/退出码**

支持 `--frames <positive uint64>`；仅 Rendered 帧计数，NeedsRecreate/Paused 不计数；达到 N 走正常 Shutdown。退出码固定：0 成功、2 参数、3 初始化、4 运行时、5 Validation；CTest 注册 1 帧与 300 帧，timeout 30/120 秒。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R application.sandbox-arguments; ctest --preset windows-msvc-debug -R "application.sandbox-(1|300)-frames"`
Expected: 参数测试通过，真实 smoke 在超时前以 0 结束。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Sample Tests openspec/changes/p1-16-add-mvp-verification-suite/tasks.md
git commit -m "feat: add deterministic sandbox frame mode"
```

### Task 4: Validation error 门禁

**Files:** Modify diagnostics/Sandbox; Create gate tests.

- [ ] **Step 1: 写注入错误退出测试**

```cpp
SP_TEST(validation_gate_returns_failure_after_error) {
    VulkanDiagnostics d(sink); d.OnMessage(ErrorSeverity,ValidationType,"known error");
    SP_CHECK(EvaluateValidationExit(d)==SandboxExitCode::ValidationError);
}
SP_TEST(validation_gate_succeeds_at_zero) { VulkanDiagnostics d(sink); SP_CHECK(EvaluateValidationExit(d)==SandboxExitCode::Success); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.validation-gate`
Expected: FAIL，错误计数未影响退出码。

- [ ] **Step 3: 写最小实现**

Diagnostics 保留线程安全 error count 和首批错误文本；Sandbox Shutdown 后、销毁 diagnostics 前读取 count，非零记录摘要并返回 5。测试注入走同一 public-to-backend diagnostics path，不制造未定义 Vulkan 行为。

- [ ] **Step 4: 验证 GREEN 与正常路径**

Run: `ctest --preset windows-msvc-debug -R vulkan.validation-gate; ctest --preset windows-msvc-debug -R application.sandbox-300-frames`
Expected: 注入测试证明非零，正常 300 帧报告 zero errors/exit 0。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Core/Backends/Vulkan Sample Tests openspec/changes/p1-16-add-mvp-verification-suite/tasks.md
git commit -m "test: fail gpu smoke on validation errors"
```

### Task 5: Phase 1 聚合验证入口

**Files:** Create script/docs; Create script tests.

- [ ] **Step 1: 写 dry-run 顺序测试**

Run: `pwsh -File scripts/verify-phase1.ps1 -DryRun`
Expected: 在脚本创建前 FAIL。

- [ ] **Step 2: 定义精确阶段**

脚本参数 `-SkipGpu`；顺序固定为 fresh configure→Debug build→CPU tests→architecture→Release build→Release CPU→Debug GPU 300 frames→resize smoke→strict validate C01–C16。每阶段执行外部命令并在 `$LASTEXITCODE -ne 0` 时抛出包含阶段名的错误。

- [ ] **Step 3: 写文档**

文档列出 Windows/VS/Vulkan SDK/Validation Layer/桌面会话前置、CPU-only 命令、完整命令、退出码、日志定位；DryRun 输出上述阶段且不执行子进程。

- [ ] **Step 4: 验证 dry-run 与 CPU 模式**

Run: `pwsh -File scripts/verify-phase1.ps1 -DryRun; pwsh -File scripts/verify-phase1.ps1 -SkipGpu`
Expected: 顺序文本完整；CPU 模式成功且明确打印 GPU skipped by option。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add scripts docs/testing openspec/changes/p1-16-add-mvp-verification-suite/tasks.md
git commit -m "test: add phase one verification entrypoint"
```

### Task 6: 干净目录完整矩阵

**Files:** Modify only evidence/task docs as generated by workflow; do not commit build output.

- [ ] **Step 1: 创建全新验证构建目录**

Run: `pwsh -File scripts/verify-phase1.ps1`
Expected: Debug/Release、CPU、architecture、300 帧、resize、strict 全部 PASS。

- [ ] **Step 2: 确认测试发现数量与标签**

Run: `ctest --test-dir build/windows-msvc -C Debug --show-only=json-v1`
Expected: 每个测试均有合规标签，CPU/GPU 集合非空。

- [ ] **Step 3: 检查 Validation 证据**

Run: `ctest --preset windows-msvc-debug -L gpu --output-on-failure`
Expected: GPU tests 全通过，300 帧与 resize 输出 error count 0。

- [ ] **Step 4: strict validation**

Run: `openspec.cmd validate p1-16-add-mvp-verification-suite --type change --strict --json --no-interactive`
Expected: `valid: true`、issues 为空。

- [ ] **Step 5: 更新 3.2 并提交**

```powershell
git add openspec/changes/p1-16-add-mvp-verification-suite/tasks.md
git commit -m "docs: record complete mvp verification"
```

## 完成门禁

Requirement 映射：标签→Task 1；泄漏→Task 2；固定帧→Task 3；Validation→Task 4；聚合验证→Task 5/6。OpenSpec verify 通过后归档。
