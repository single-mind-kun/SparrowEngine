# Design

## Context

`Renderer.h` 使用固定大小的两帧数组，render-finished semaphore 当前随 frame slot 保存。 直接前置为 P2.C06、P2.C09。

## Goals / Non-Goals

**Goals**

- 交付可配置 frame slots。
- 交付每图像呈现同步。
- 交付延迟回收与失败。

**Non-Goals**

- 当前只交付可配置 frame slots 和回收，帧性能可视化留待后续阶段。

## Decisions

默认保留两帧，可配置 1–3 帧。每个 frame slot 持有 command、fence 和 acquire semaphore；render-finished semaphore 随 swapchain image 管理。利用 fence 回收 frame slot，按重新 Acquire 同一张图像的顺序复用呈现 semaphore。

- **可配置 frame slots**。增加受检创建入口和 RendererConfig；默认构造路径保持两帧。使用 vector<FrameContext>；仅在准备好 Submit 后重置 fence，提交失败时禁止将未提交 fence 当作 in-flight。
- **每图像呈现同步**。区分 graphics fence 和 present queue 完成；正常 frame loop 不 WaitIdle，重建/关闭时走显式队列 drain 后销毁旧代资源。
- **延迟回收与失败**。在 slot 挂载回收对象，用现有 FrameToken generation 检查。关闭中断的帧时，图形队列以仅等待的提交消费已获取图像的 semaphore。GPU smoke 复用 descriptor 绘制与 shader，批量上传后回读像素，另运行 300 帧和 resize。

## Risks / Trade-offs

- graphics fence 不能证明 present 已消费信号；用每图像 semaphore 并在重建时同步 present queue。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"` 为实施期间的改动范围测试。合并使用 `Frames` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
