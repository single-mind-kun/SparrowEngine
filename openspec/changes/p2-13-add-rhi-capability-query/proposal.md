# Proposal

## Why

DeviceCapabilities 当前仅有 dynamicRendering 和 swapchain，功能协商仍需依赖后端私有信息。

## What Changes

- **能力和限制**。逻辑设备应报告实际启用的功能与可用于校验资源的 limits，并保留原 AdapterInfo 筛选行为。
- **格式能力**。查询应区分 sampled、storage、color/depth attachment、copy 用量组合以及不支持的格式。
- **查询与创建一致**。相同设备的资源创建与查询应对描述符支持给出一致判断。

## Capabilities

### New Capabilities

- `rhi-device-capability-query` 提供设备能力查询的可验收契约。

### Modified Capabilities

- `rhi-core-contracts` 更新「能力查询」需求。

## Impact

- 直接前置为 Phase 1 基线，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/Capabilities.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`、`Core/Backends/Vulkan/Private/VulkanDeviceApi.h`。详细文件与测试见 [Superpowers 实施计划](../../../docs/superpowers/plans/2026-12-17-p2-13-add-rhi-capability-query.md)。
