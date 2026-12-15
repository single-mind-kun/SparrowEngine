# Proposal

## Why

Vulkan Device 和呈现 Queue 就绪后，需要受 RHI 管理的 Swapchain 才能获取窗口图像并呈现。当前 Swapchain 实现没有完整创建、图像视图、Acquire/Present 状态或明确的重建信号。

## What Changes

- 查询 Surface capabilities、format 和 present mode。
- 创建 Swapchain、交换图像及其 Image View。
- 提供 Acquire Next Image 和 Present 操作。
- 将 OutOfDate、Suboptimal 和暂停状态转换为后端无关结果。
- 增加 Swapchain 创建和 acquire/present smoke test。

## Capabilities

### New Capabilities

- `vulkan-swapchain`: 定义 Vulkan Swapchain 创建、图像获取、呈现和状态报告行为。

### Modified Capabilities

无。

## Impact

- 完成并迁移现有 `SpVKSwapchain` 代码。
- 暂不实现 resize 重建策略；P1.C15 专门处理。
- P1.C13 依赖本 capability。
