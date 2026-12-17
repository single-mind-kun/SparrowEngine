# Proposal

## Why

当前 Debug Messenger 只处理验证日志，捕获中难以关联对象与命令区间。

## What Changes

- **命令标签**。Recording 命令列表应支持 push、pop 和 insert debug marker，并校验嵌套与状态。
- **对象名称**。逻辑设备应可按类型为 Buffer、Texture、Pipeline、CommandList 设置调试名称。
- **可选扩展回退**。缺少调试扩展或入口点时，合法 debug marker 和名称调用应成功并保持渲染行为。

## Capabilities

### New Capabilities

- `rhi-debug-markers` 提供GPU 调试标记的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 Phase 1 基线，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Core/RHI/Public/Sparrow/RHI/DebugMarker.h`、`Tests/Fakes/RHI/FakeRhiObjects.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`。详细文件与测试见 [Superpowers 实施计划](../../../docs/superpowers/plans/2026-12-17-p2-14-add-rhi-debug-markers.md)。
