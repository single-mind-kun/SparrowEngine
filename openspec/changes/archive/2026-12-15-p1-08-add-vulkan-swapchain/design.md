# Design

## Context

Vulkan Device、Surface 和 Present Queue 已可用。现有 Swapchain 类只有部分创建逻辑，缺少 RHI 状态和完整资源所有权。

## Goals / Non-Goals

**Goals:** 创建 Swapchain/Image View；Acquire/Present；把 Vulkan 状态映射为 RHI 结果。

**Non-Goals:** 不处理 resize 重建策略、不创建 depth/render graph 资源、不支持多窗口。

## Decisions

1. 配置选择函数是纯逻辑，可用合成 Surface capabilities 做 CPU 测试。
2. 首选 BGRA8 SRGB/UNORM 兼容格式和 mailbox，其次 FIFO；extent 遵守 currentExtent 或 clamp framebuffer size。
3. image count 以 min+1 为起点并受 max 限制；sharing mode 根据 queue family 是否分离选择。
4. Swapchain owner 持有 VkSwapchainKHR、图像列表和 Image View；交换图像本身不单独销毁。
5. Acquire/Present 映射为 Success/Suboptimal/OutOfDate/Error，不在本层自动重建。

## Risks / Trade-offs

- **[Risk] 格式选择与 Pipeline 不一致** → 最终格式作为 Swapchain description 返回给 Pipeline 创建。
- **[Risk] 驱动返回额外图像** → 以实际查询数量分配视图。
- **[Trade-off] 重建留到 P1.C15** → 本 change 测试状态映射，但不隐藏生命周期决策。

## Migration Plan

提取配置选择函数；完成创建/销毁和视图；实现 Acquire/Present；加入本机 smoke；将旧 Swapchain 类调用迁移到 Backend 实现。
