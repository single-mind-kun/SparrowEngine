# Proposal

## Why

RHI 需要为后续 GPU profiling 提供原始或转换后的时间数据与就绪状态。

## What Changes

- **池创建与记录**。设备应在支持时间戳的 graphics queue 上创建池，命令列表应校验 reset/write 的范围、归属和记录状态。
- **结果读取**。读取应提供逐 slot availability，并在结果尚未就绪时立即返回。
- **时间差转换**。调用方应能用同一池的可用结果按 valid bits 计算一次回绕内时间差。

## Capabilities

### New Capabilities

- `rhi-timestamp-queries` 提供GPU 时间戳查询的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C10、P2.C13，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/TimestampQuery.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。详细文件与测试见 [Superpowers 实施计划](../../../docs/superpowers/plans/2026-12-17-p2-15-add-rhi-timestamp-queries.md)。
