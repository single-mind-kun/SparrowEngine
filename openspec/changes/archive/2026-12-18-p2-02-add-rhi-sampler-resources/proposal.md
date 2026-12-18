# Proposal

## Why

后续采样 descriptor 需要能够独立创建并检验寻址与过滤状态。

## What Changes

- **采样参数**。设备应支持独立 min/mag/mip filter、U/V/W 地址模式以及有限且有序的 LOD 范围。
- **各向异性限制**。设备应对可选各向异性执行能力和数值检查。
- **采样器生命周期**。Sampler应在合法状态映射到后端参数并拥有底层对象。

## Capabilities

### New Capabilities

- `rhi-sampler-resources` 提供采样器的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 Phase 1 基线，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/Sampler.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`、`Core/Backends/Vulkan/Private/VulkanDeviceApi.h`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-02-add-rhi-sampler-resources.md)。
