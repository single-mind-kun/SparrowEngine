# Proposal

## Why

离屏渲染和上传需要统一声明访问，MVP 的 TransitionColorAttachment 仅覆盖交换图像的两种布局。

## What Changes

- **显式状态转换**。Recording 状态下应支持 Buffer 和指定 texture mip/layer 范围的显式 before/after 转换。
- **提交状态事务**。队列应只在后端提交成功后发布状态差分，Reset应丢弃未提交变更。
- **呈现与上传迁移**。MVP 呈现及上传命令应与同一状态模型一致。

## Capabilities

### New Capabilities

- `rhi-resource-barriers` 提供资源状态与屏障的可验收契约。

### Modified Capabilities

- `vulkan-device-queues` 更新「设备适用性检查」需求。

## Impact

- 直接前置为 P2.C03、P2.C08，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/ResourceBarrier.h`、`Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Tests/Fakes/RHI/FakeRhiObjects.h`、`Core/Backends/Vulkan/Private/VulkanCommandList.cpp`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-09-add-rhi-resource-barriers.md)。
