# Design

## Context

Vulkan Backend 已拥有 Instance 和 Surface。MVP 后续使用 dynamic rendering，因此设备选择必须验证 Vulkan 1.3 和相应 feature，再创建图形/呈现 Queue。

## Goals / Non-Goals

**Goals:** 确定性选择 Physical Device；创建 Logical Device；暴露 RHI Device/Queue；提供诊断。

**Non-Goals:** 不创建 Swapchain、Command Pool、资源分配器或多 GPU 聚合。

## Decisions

1. 必需条件：Vulkan 1.3、swapchain extension、dynamicRendering、图形 Queue 和当前 Surface 的呈现支持。
2. 候选先过滤必需条件，再按 discrete GPU、显存和可选能力评分；同分使用稳定设备标识排序。
3. 图形和呈现 Family 可相同或分离；只为唯一 Family 创建一次 QueueCreateInfo。
4. Device owner 持有 Physical/Logical Device 信息，Queue wrapper 非拥有原生 VkQueue，但生命周期受 Device 约束。
5. 错误报告列出每个候选被拒原因，便于无适用设备诊断。

## Risks / Trade-offs

- **[Risk] 强制 Vulkan 1.3 排除旧硬件** → 与 MVP 技术基线一致，避免 render pass 兼容分支。
- **[Risk] 设备评分在不同驱动变化** → 明确稳定 tie-break，测试只断言约束而非具体 GPU 名称。
- **[Trade-off] MVP 只请求一条图形/呈现 Queue** → Phase 2 capability 查询后再扩展并行 Queue。

## Migration Plan

迁移 Physical Device 评分；实现 queue family 查询与 Device 创建；包装 Queue；加入假枚举单元测试和本机集成测试；让旧 Device 调用点转向 RHI。
