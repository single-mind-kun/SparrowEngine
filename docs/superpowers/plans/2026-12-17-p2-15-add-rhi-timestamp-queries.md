# P2.C15 GPU 时间戳查询 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/p2-15-add-rhi-timestamp-queries/proposal.md)约定的GPU 时间戳查询。

**Architecture** 仅支持 graphics queue；用 QueryPool 管理 slot，通过 command reset/write、fence 和 availability 确定可读状态。使用 valid bits 与 timestampPeriod 将 tick 差转换为纳秒。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/TimestampQuery.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Core/RHI/Public/Sparrow/RHI/CommandList.h`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Core/Backends/Vulkan/Private/VulkanTimestampQuery.cpp`
- `Core/Backends/Vulkan/Private/VulkanCommandList.cpp`
- `Core/Backends/Vulkan/Private/VulkanQueue.cpp`
- `Tests/RHI/TimestampQueryTests.cpp`
- `Tests/Backends/Vulkan/TimestampSmoke.cpp`
- `Tests/RHI/TimestampQueryTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/TimestampQueryTests.cpp` 写入用例 1「无时间戳能力」。测试输入为graphics queue 的 timestampValidBits 为 0 后请求查询池，断言返回 Unsupported，后端未创建 query pool。
- [ ] 在 `Tests/RHI/TimestampQueryTests.cpp` 写入用例 2「提交尚未完成」。测试输入为写入时间戳后在 fence signal 前读取，断言状态为 NotReady，无阻塞；完成后可得到原始 ticks。
- [ ] 在 `Tests/RHI/TimestampQueryTests.cpp` 写入用例 3「低位回绕」。测试输入为validBits=8，begin=250，end=4，period=2 ns，断言转换返回 20 ns；validBits=64 的实现无移位溢出。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_timestamp_query`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_timestamp_query`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 池创建与记录

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/TimestampQuery.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] 选择有限的 pipeline stage enum，Vulkan 映射 vkCmdWriteTimestamp2；在 rendering scope 外 reset，Pending 时禁止覆盖同一 slot。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_timestamp_query` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"`。检查本项返回 Unsupported，后端未创建 query pool。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 结果读取

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanTimestampQuery.cpp`、`Core/Backends/Vulkan/Private/VulkanCommandList.cpp`、`Core/Backends/Vulkan/Private/VulkanQueue.cpp`。

- [ ] 禁用 WAIT_BIT；结合 submission generation 跟踪已写 slot，避免把上一轮结果当成本轮结果；命令保留 pool 至安全回收。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_timestamp_query` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"`。检查本项状态为 NotReady，无阻塞；完成后可得到原始 ticks。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 时间差转换

对应 OpenSpec 1.3。涉及 `Core/RHI/Public/Sparrow/RHI/TimestampQuery.h`、`Tests/RHI/TimestampQueryTests.cpp`、`Tests/Backends/Vulkan/TimestampSmoke.cpp`。

- [ ] 以无符号差及位掩码处理回绕；bits=64 使用全位掩码；结果转 double 再乘 period。GPU 测试不规定固定耗时阈值。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_timestamp_query` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"`。检查本项转换返回 20 ns；validBits=64 的实现无移位溢出。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 在 `Tests/CMakeLists.txt` 将 `Tests/Backends/Vulkan/TimestampSmoke.cpp` 注册为 `vulkan.timestamp-smoke`，标签使用 `integration;gpu;smoke`。完整 Phase 回归执行该测试，设备不支持时间戳时记录 capability 原因。
- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-15-add-rhi-timestamp-queries --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
