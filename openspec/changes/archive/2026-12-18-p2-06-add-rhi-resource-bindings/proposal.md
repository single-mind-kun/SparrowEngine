# Proposal

## Why

设定布局后，渲染仍缺少可写入且可在提交中使用的资源集。

## What Changes

- **资源集创建**。设备应按布局检查资源类型、数组范围、归属及必需槽填充，失败时不可见部分 set。
- **绑定与动态偏移**。命令列表应在 Recording 中对当前 pipeline 绑定资源集，dynamic offset 按 binding、arrayIndex 递增传递。
- **Descriptor Pool 生命周期**。后端应回收创建失败与完成后的分配，记录中及 Pending 的 set应继续有效。

## Capabilities

### New Capabilities

- `rhi-resource-bindings` 提供资源绑定的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C04、P2.C05，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/ResourceBinding.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`、`Core/RHI/Public/Sparrow/RHI/CommandList.h`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-06-add-rhi-resource-bindings.md)。
