# Design

## Context

三角形在初始 extent 可运行，但 Window resize、最小化和驱动 OutOfDate 尚未处理。MVP 采用保守同步重建，不提前优化无停顿切换。

## Goals / Non-Goals

**Goals:** resize 状态机；零 extent 暂停；安全重建；恢复三角形。

**Non-Goals:** 不支持多窗口、并行旧新 Swapchain、离屏 resize 或无停顿资源迁移。

## Decisions

1. Renderer 维护 Active、PausedZeroExtent、RecreatePending、Failed 状态；Window 事件和 RHI 状态只设置转换请求。
2. 零 extent 时只轮询事件并返回 Paused，不 sleep 忙循环、不 Acquire。
3. MVP 重建在所有 frame Fence 完成后调用 Device WaitIdle，销毁旧 Image View/Swapchain，再创建新对象。
4. Pipeline 依赖 color format；若 format 变化则重建 Pipeline，否则仅更新 dynamic viewport/scissor。
5. Fake 测试完整覆盖 resize、连续 resize、最小化/恢复和 acquire/present 状态。

## Risks / Trade-offs

- **[Risk] 事件和 OutOfDate 同时到达导致重复重建** → 合并为单一 RecreatePending 并消费最新非零 extent。
- **[Risk] WaitIdle 卡顿** → MVP 接受；Phase 2 使用逐帧资源回收优化。
- **[Risk] 重建失败** → 保留 Failed 或待重试状态并输出结构化错误，不继续使用旧失效资源。

## Migration Plan

扩展 Renderer 状态；加入 Window resize 输入；实现 Swapchain recreate helper；加入 Fake 状态机和本机交互 smoke；确认 Validation 零错误。
