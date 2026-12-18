# Proposal

## Why

MVP 只能通过一个 opaque color view 渲染，离屏目标及深度附件需要独立描述。

## What Changes

- **颜色与深度描述**。命令接口应支持至少一个颜色附件、可选深度附件，以及每个附件的 load/store 和 clear 值。
- **附件兼容性**。渲染前应检查用量、aspect、有效区域和与 pipeline 的附件格式签名。
- **保留现有绘制入口**。现有交换链三角形应继续通过原 BeginRendering 路径正常运行，离屏路径应接收应用保证的附件使用顺序。

## Capabilities

### New Capabilities

- `rhi-render-targets` 提供颜色与深度附件的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C01，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/RenderingCommands.h`、`Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Tests/Fakes/RHI/FakeRhiObjects.h`、`Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-03-add-rhi-render-targets.md)。
