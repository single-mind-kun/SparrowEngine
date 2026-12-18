# Proposal

## Why

当前 Renderer 固定两帧，并按 frame slot 复用呈现信号；配置和回收需区分提交与呈现的完成条件。

## What Changes

- **可配置 frame slots**。Renderer应支持 1–3 个 frame slots，默认 2，并为每个 slot 管理 command、fence 和 acquire semaphore。
- **每图像呈现同步**。Renderer应按 swapchain image 保存 render-finished semaphore 并在安全重建后重置其集合。
- **延迟回收与失败**。Renderer应在关联 fence 完成后才释放 slot 资源，帧中断仍保持有效的恢复或关闭路径。

## Capabilities

### New Capabilities

- `renderer-frame-contexts` 提供多帧上下文的可验收契约。

### Modified Capabilities

- `renderer-frame-lifecycle` 更新「每帧同步」需求。

## Impact

- 直接前置为 P2.C06、P2.C09，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/Renderer/Public/Sparrow/Renderer/Renderer.h`、`Core/Renderer/Private/Renderer.cpp`、`Tests/Renderer/RendererTests.cpp`、`Core/Backends/Vulkan/Private/VulkanSwapchain.cpp`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-10-add-multi-frame-contexts.md)。
