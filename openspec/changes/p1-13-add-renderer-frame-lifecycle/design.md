# Design

## Context

Swapchain、Command List 和同步能力独立存在，但应用不应直接编排。Renderer 需要最小 FrameContext 状态机，为三角形和 resize 提供稳定入口。

## Goals / Non-Goals

**Goals:** `sparrow_renderer`；双帧上下文；Acquire/record/submit/present；Fake 调用顺序；可恢复状态。

**Non-Goals:** 不实现 Render Graph、多线程录制、材质、场景或具体三角形资源。

## Decisions

1. Renderer 拥有 Swapchain 引用和固定数量 FrameContext；每个 context 有 Command List、imageAvailable、renderFinished、Fence。
2. `BeginFrame` 返回包含图像索引和可记录 Command List 的短生命周期 FrameToken；`EndFrame` 消费 token，防止重入。
3. 绘制内容由上层编码回调或独立 RenderPass 对象记录；Renderer 只负责帧编排。
4. 状态结果分为 Rendered、Paused、NeedsRecreate 和 Error；OutOfDate 不当作致命错误。
5. MVP 错误恢复优先保持状态一致，无法恢复的 Backend 错误使 Renderer 进入 Failed 并拒绝后续帧。

## Risks / Trade-offs

- **[Risk] FrameToken 逸出帧范围** → token 不可复制并带 generation 校验。
- **[Risk] 同步死锁** → Fake 故障注入覆盖 acquire/record/submit 各阶段失败。
- **[Trade-off] 固定两帧并行** → MVP 简单；Phase 2 由 Swapchain 和配置决定数量。

## Migration Plan

创建 Renderer target；实现 Fake 顺序测试；实现 Vulkan 空帧 BeginRendering/EndRendering；Sandbox 后续改用 Renderer。
