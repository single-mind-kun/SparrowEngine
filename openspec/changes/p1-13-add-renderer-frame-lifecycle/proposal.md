# Proposal

## Why

应用不应直接协调 Acquire、Command Recording、Submit 和 Present。需要一个最小 Renderer 帧生命周期，把 RHI 对象按确定顺序编排，并允许 Fake RHI 在无 GPU 环境验证成功与失败路径。

## What Changes

- 建立 `sparrow_renderer` target 和最小 Renderer 接口。
- 定义 Begin Frame、命令记录、End Frame、Submit 和 Present 顺序。
- 管理 MVP 所需的每帧 Fence/Semaphore。
- 将 Acquire/Present 的可恢复状态返回给上层。
- 增加 Fake RHI 调用顺序和 Vulkan 空帧 smoke test。

## Capabilities

### New Capabilities

- `renderer-frame-lifecycle`: 定义 Renderer 每帧图像获取、命令记录、提交、呈现和错误传播行为。

### Modified Capabilities

无。

## Impact

- 新增 Renderer 模块，依赖 RHI、Swapchain 和 Command Submission。
- 不包含具体三角形绘制内容；P1.C14 专门交付可见渲染结果。
- P1.C14 和 P1.C15 依赖本 capability。
