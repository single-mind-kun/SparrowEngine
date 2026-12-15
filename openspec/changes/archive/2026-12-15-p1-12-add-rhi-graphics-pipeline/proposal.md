# Proposal

## Why

Shader 产物和 Vertex Buffer 就绪后，还需要后端无关的 Shader Module 与 Graphics Pipeline 契约才能描述三角形绘制状态。该能力应覆盖 MVP 必需状态，不提前构建完整材质或 Descriptor 系统。

## What Changes

- 定义 Shader stage、vertex layout、primitive、rasterization 和 color target 描述符。
- 定义 RHI Shader Module、Pipeline Layout 和 Graphics Pipeline 生命周期。
- 在 Vulkan Backend 创建对应 Shader Module 和 Pipeline。
- 支持 MVP 的无资源绑定 Pipeline Layout。
- 增加描述符校验、Fake RHI 和 Vulkan Pipeline 创建测试。

## Capabilities

### New Capabilities

- `rhi-graphics-pipeline`: 定义 MVP 图形 Shader 与固定功能 Pipeline 的后端无关创建和生命周期行为。

### Modified Capabilities

无。

## Impact

- 扩展 RHI 和 Vulkan Backend。
- Descriptor、Texture、Depth 和 Pipeline Cache 不在本 change 范围。
- P1.C14 依赖本 capability。
