# Proposal

## Why

固定尺寸三角形无法应对真实窗口生命周期。窗口 resize、最小化或 Surface 状态变化会使 Swapchain 失效，若没有明确的暂停和重建策略，应用会产生 Vulkan 错误或忙循环。

## What Changes

- 监听 framebuffer resize 并标记 Swapchain 需要重建。
- 处理 Acquire/Present 返回的 OutOfDate 和 Suboptimal。
- framebuffer 为零尺寸时暂停获取与呈现，等待恢复。
- 在安全同步点重建 Swapchain 及其相关资源。
- 增加 Fake RHI 状态机测试和本机 resize/minimize/restore smoke test。

## Capabilities

### New Capabilities

- `swapchain-resize-handling`: 定义窗口大小变化、最小化和 Surface 失效时 Renderer 暂停与重建 Swapchain 的行为。

### Modified Capabilities

无。

## Impact

- 扩展 Window 事件、Swapchain 状态和 Renderer 帧生命周期的协作。
- 不引入多窗口或离屏 Swapchain。
- P1.C16 依赖本 capability。
