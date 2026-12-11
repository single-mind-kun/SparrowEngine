# Proposal

## Why

前序 change 提供了窗口、RHI、Vulkan Backend、Buffer、Pipeline 和帧生命周期，但尚未形成可见的端到端渲染结果。MVP 需要通过公共 Renderer/RHI 绘制三角形，证明模块边界能够完成真实工作。

## What Changes

- 定义 MVP 顶点数据和 Vertex/Fragment Shader。
- 使用 RHI Buffer 和 Graphics Pipeline 记录绘制命令。
- 由 Renderer 在每帧清屏并绘制 RGB 三角形。
- 更新 Sandbox，使其只通过公共 Platform、RHI 和 Renderer 接口组装应用。
- 增加 Fake RHI 绘制序列测试和 Vulkan 视觉 smoke test。

## Capabilities

### New Capabilities

- `mvp-triangle-rendering`: 定义 Sandbox 通过公共引擎接口持续绘制并呈现 RGB 三角形的端到端行为。

### Modified Capabilities

无。

## Impact

- 修改 Sandbox 并连接 P1 前序模块。
- Application 公共代码不再包含或转换具体 Vulkan 类型。
- P1.C15 和 P1.C16 依赖本 capability。
