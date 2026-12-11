# Design

## Context

Vulkan 1.3 Device、Shader SPIR-V 和 Buffer 已规划。本 change 使用 dynamic rendering 创建最小 Graphics Pipeline，避免为 MVP 引入 RenderPass 对象层。

## Goals / Non-Goals

**Goals:** Shader Module；顶点布局；MVP 固定状态 Pipeline；绑定接口；Fake/Vulkan 测试。

**Non-Goals:** 不支持 Descriptor、Depth、Blend 配置矩阵、Pipeline Cache、热重载或多 color target。

## Decisions

1. `ShaderModuleDesc` 包含 stage 和 SPIR-V bytes；创建时 Backend 拷贝/消费数据，之后不依赖输入生命周期。
2. `GraphicsPipelineDesc` 显式描述 vertex bindings/attributes、triangle list、viewport/scissor dynamic state、rasterization 和单一 color format。
3. 使用 Vulkan 1.3 dynamic rendering，Pipeline 创建链提供 color attachment format；绘制时 Command List BeginRendering。
4. MVP Pipeline Layout 为空，不创建 Descriptor Set Layout 或 Push Constant。
5. 公共层做 stage 完整性和描述符一致性校验，Fake Backend 记录 bind。

## Risks / Trade-offs

- **[Risk] 设备不支持 dynamic rendering** → P1.C07 把该 feature 设为设备必需条件。
- **[Risk] Vertex format 映射错误** → 小型显式 format 表和参数化测试。
- **[Trade-off] 固定无 Blend/Depth MVP** → 后续 capability 增量扩展描述符，避免现在泛化。

## Migration Plan

扩展 RHI/Fake；实现 SPIR-V 校验与 Vulkan Shader Module；实现 dynamic-rendering Pipeline；加入创建/绑定测试；P1.C14 消费接口。
