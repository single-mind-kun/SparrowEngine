# Proposal

## Why

Vulkan graphics pipeline 创建目前传空 VkPipelineCache，重启后无法复用驱动缓存。

## What Changes

- **读取和兼容性**。开启缓存时应校验文件长度、应用版本、vendorID、deviceID 与 pipelineCacheUUID，并报告命中或回退。
- **创建和并发**。设备应在 graphics pipeline 创建中使用同一有效 cache，并协调访问与 snapshot。
- **原子保存**。保存应在同目录临时文件写完后替换正式文件，写入错误保留之前的缓存和管线功能。

## Capabilities

### New Capabilities

- `rhi-pipeline-cache` 提供持久化 Pipeline Cache的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C05，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/Types.h`、`Core/Backends/Vulkan/Private/VulkanPipelineCache.h`、`Core/Backends/Vulkan/Private/VulkanPipelineCache.cpp`、`Core/Backends/Vulkan/Private/VulkanPipeline.cpp`。详细文件与测试见 [Superpowers 实施计划](../../../docs/superpowers/plans/2026-12-17-p2-11-add-pipeline-cache.md)。
