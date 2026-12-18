# Proposal

## Why

大块 GPU-only 数据需要异步批量 staging，不能借用直接 CPU 写 GPU-only Buffer 的接口。

## What Changes

- **上传批次与范围**。队列应校验 Buffer/Texture copy destination、区域、pitch 和输入长度，并在入队时复制调用方内存。
- **Staging 与批量提交**。队列应把多个请求放入同一次 graphics queue 提交，并返回能查询完成的 ticket。
- **上传失败恢复**。队列应在提交失败时保持可重新提交，在成功提交完成前禁止重用其 staging 和命令上下文。

## Capabilities

### New Capabilities

- `rhi-resource-upload` 提供批量资源上传的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C07，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/UploadQueue.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`、`Core/Backends/Vulkan/Private/VulkanUploadQueue.cpp`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-08-add-resource-upload-queue.md)。
