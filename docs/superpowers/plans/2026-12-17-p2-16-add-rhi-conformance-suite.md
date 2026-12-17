# P2.C16 Fake 与 Vulkan 契约测试 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/p2-16-add-rhi-conformance-suite/proposal.md)约定的Fake 与 Vulkan 契约测试。

**Architecture** 同一组用例通过 Fixture 工厂在 Fake/Vulkan 上实例化。保持窗口和设备准备在 fixture 内部，适配可选 feature，Vulkan 运行统一统计 Validation，最终回归同时覆盖 Phase 1 入口。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Tests/RHI/ConformanceCases.h`
- `Tests/RHI/FakeConformance.cpp`
- `Tests/Backends/Vulkan/VulkanConformance.cpp`
- `Tests/CMakeLists.txt`
- `Tests/TestSupport/TestHarness.h`
- `Tests/Install/consumer/main.cpp`
- `Tests/CMake/CheckInstallConsumer.cmake`
- `scripts/verify-phase2.ps1`
- `docs/testing/phase-2-verification.md`
- `README.md`
- `Tests/RHI/FakeConformance.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/FakeConformance.cpp` 写入用例 1「公共错误一致」。测试输入为两个 fixture 分别为同一无效 TextureDesc 与无效 binding 布局创建资源，断言都返回相同 ErrorCode 和无副作用的结果。
- [ ] 在 `Tests/RHI/FakeConformance.cpp` 写入用例 2「能力或验证环境缺失」。测试输入为设备不支持时间戳，或 Windows GPU 验收环境缺少 Validation Layer，断言时间戳子用例标出因能力跳过；Validation Layer 缺失时验收返回失败。
- [ ] 在 `Tests/RHI/FakeConformance.cpp` 写入用例 3「隔离安装消费者」。测试输入为在安装目录之外用 find_package 构建消费者并运行 Windows 发布包验收，断言SDK 公共边界检查和消费者通过，Debug GPU Validation error 为零，Release 发布包可运行。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_rhi_conformance_fake`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_rhi_conformance_fake`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 共享契约矩阵

对应 OpenSpec 1.1。涉及 `Tests/RHI/ConformanceCases.h`、`Tests/RHI/FakeConformance.cpp`、`Tests/Backends/Vulkan/VulkanConformance.cpp`、`Tests/CMakeLists.txt`。

- [ ] 共享 case 覆盖资源、绑定、上传读回、barrier 原子失败、帧/时间戳与 capability；分别注册 rhi.conformance-fake 和 rhi.conformance-vulkan。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_rhi_conformance_fake` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"`。检查本项都返回相同 ErrorCode 和无副作用的结果。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 环境与能力区分

对应 OpenSpec 1.2。涉及 `Tests/Backends/Vulkan/VulkanConformance.cpp`、`Tests/TestSupport/TestHarness.h`、`Tests/CMakeLists.txt`。

- [ ] Debug Vulkan fixture 显式启用 Validation，统计被调用的必需 case；Optional case 按单项理由报告，初始化/验证错误不得被 SKIP 吞掉。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_rhi_conformance_fake` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"`。检查本项时间戳子用例标出因能力跳过；Validation Layer 缺失时验收返回失败。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 阶段验证入口

对应 OpenSpec 1.3。涉及 `Tests/Install/consumer/main.cpp`、`Tests/CMake/CheckInstallConsumer.cmake`、`scripts/verify-phase2.ps1`、`docs/testing/phase-2-verification.md`、`README.md`。

- [ ] 为消费者引用 Phase 2 公共头但只链接导出 target；运行 Phase 门禁，记录 commit、SDK/驱动、CTest 结果及跳过的可选能力，阶段状态在通过后更新。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_rhi_conformance_fake` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"`。检查本项SDK 公共边界检查和消费者通过，Debug GPU Validation error 为零，Release 发布包可运行。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Phase`。确认Phase 门禁全部通过。
- [ ] 运行 `openspec.cmd validate p2-16-add-rhi-conformance-suite --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
