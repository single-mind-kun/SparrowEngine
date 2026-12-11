# Proposal

## Why

绘制三角形需要创建 Vertex Buffer 并把 CPU 数据传输到 GPU。RHI 目前缺少 Buffer 描述符、生命周期和最小上传行为，Renderer 不能以 API 无关方式提供顶点数据。

## What Changes

- 定义 Buffer usage、大小和内存访问描述符。
- 定义 RHI Buffer 创建、映射或上传和销毁行为。
- 在 Vulkan Backend 实现 Buffer、内存分配和绑定。
- 提供 MVP 所需的 host-visible 上传路径。
- 增加 Fake RHI 生命周期测试和 Vulkan Buffer 数据往返测试。

## Capabilities

### New Capabilities

- `rhi-buffer-resources`: 定义后端无关 Buffer 创建、数据上传、访问限制和生命周期行为。

### Modified Capabilities

无。

## Impact

- 扩展 RHI 公共资源接口和 Vulkan Backend。
- 高性能 Staging Queue 和通用内存分配器留到 Phase 2。
- P1.C12 和 P1.C14 依赖本 capability。
