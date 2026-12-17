# Design

## Context

`QueueSubmitDesc` 已能关联 fence，C13 提供 graphics queue 的 timestamp 位数和周期。 直接前置为 P2.C10、P2.C13。

## Goals / Non-Goals

**Goals**

- 交付池创建与记录。
- 交付结果读取。
- 交付时间差转换。

**Non-Goals**

- 提供时间戳基础契约，完整帧 profiler 留待 Phase 5。

## Decisions

仅支持 graphics queue；用 QueryPool 管理 slot，通过 command reset/write、fence 和 availability 确定可读状态。使用 valid bits 与 timestampPeriod 将 tick 差转换为纳秒。

- **池创建与记录**。选择有限的 pipeline stage enum，Vulkan 映射 vkCmdWriteTimestamp2；在 rendering scope 外 reset，Pending 时禁止覆盖同一 slot。
- **结果读取**。禁用 WAIT_BIT；结合 submission generation 跟踪已写 slot，避免把上一轮结果当成本轮结果；命令保留 pool 至安全回收。
- **时间差转换**。以无符号差及位掩码处理回绕；bits=64 使用全位掩码；结果转 double 再乘 period。GPU 测试不规定固定耗时阈值。

## Risks / Trade-offs

- 不同设备支持的位宽和周期不同，GPU 测试断言行为、不依赖耗时阈值。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../docs/testing/phase-2-verification.md)。
