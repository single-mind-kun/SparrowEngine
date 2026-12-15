# Design

## Context

前序 change 提供编译后 Shader、Vertex Buffer、Graphics Pipeline 和 Renderer FrameContext。本 change 只连接这些能力形成可见结果并清除 Application 的 Vulkan 直接依赖。

## Goals / Non-Goals

**Goals:** RGB 三角形；公共 API 组装；Fake Draw 顺序；Vulkan 可见 smoke；干净关闭。

**Non-Goals:** 不支持 index、texture、depth、camera、material、scene 或 resize 重建。

## Decisions

1. 三个顶点使用位置 `float2` 和颜色 `float3`，单一 Vertex Buffer，triangle list，`Draw(3,1)`。
2. Renderer 拥有或接收 `TrianglePass`，其初始化加载两个 SPIR-V、创建 Shader/Pipeline/Buffer，帧内只编码绘制。
3. 使用 dynamic rendering 清除 Swapchain image 为固定背景色，viewport/scissor 使用当前 extent。
4. Sandbox 是 composition root：创建 Window、选择 Vulkan Backend、创建 Renderer，但不包含任何 Vulkan 头或具体类。
5. 关闭顺序为停止帧循环、等待 Renderer/Device 完成、销毁 pass/renderer/device/surface/window。

## Risks / Trade-offs

- **[Risk] Shader/vertex layout 不一致** → 描述符和 Shader 输入位置由测试固定并在 Pipeline 创建校验。
- **[Risk] 可见性测试难自动判断** → P1.C14 用运行/Validation smoke，P1.C16 再加入图像或固定帧门禁。
- **[Trade-off] TrianglePass 是临时最小 pass** → 后续 Render Scene/Graph 取代，不进入长期公共 API。

## Migration Plan

添加 Shader/顶点数据；实现 pass；改写 Sandbox 组装；删除 Application 的 Vulkan include/dynamic_cast；运行 Fake 与本机 smoke。
