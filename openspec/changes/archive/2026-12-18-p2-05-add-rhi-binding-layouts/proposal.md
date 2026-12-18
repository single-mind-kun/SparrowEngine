# Proposal

## Why

管线当前创建空 VkPipelineLayout，绑定槽需要在创建 pipeline 前有稳定契约。

## What Changes

- **绑定槽描述**。设备应创建包含 binding number、kind、count、stage mask 和 dynamic 属性的布局并校验条目。
- **布局顺序和兼容性**。pipeline应按 set index 使用有序布局列表，同一布局中按 binding index 确定遍历顺序。
- **管线布局创建**。Vulkan应将 set 布局和 push constant 范围构造成 pipeline layout，并保留空布局入口。

## Capabilities

### New Capabilities

- `rhi-binding-layouts` 提供绑定布局的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C02、P2.C04，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/BindingLayout.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`、`Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-05-add-rhi-binding-layouts.md)。
