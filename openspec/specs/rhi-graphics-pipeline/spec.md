# rhi-graphics-pipeline Specification

## Purpose

为 MVP 定义后端无关的 Shader Module、顶点布局和 Graphics Pipeline 创建行为，并在 Vulkan Backend 中生成可绘制三角形的 Pipeline。

## Requirements

### Requirement: Shader Module 创建
RHI SHALL 从有效的 stage 和 SPIR-V 字节码创建 Shader Module，并拒绝空、未对齐或 stage 不匹配的输入。

#### Scenario: 创建 Vertex Shader Module
- **WHEN** 调用方提供有效 Vertex stage SPIR-V
- **THEN** Device 返回有效 Shader Module

#### Scenario: 空字节码
- **WHEN** Shader 字节码为空
- **THEN** Device 返回 InvalidShaderCode 且不创建后端模块

### Requirement: Graphics Pipeline 描述符
RHI MUST 校验 Shader stage、vertex layout、primitive、rasterization 和 color target 格式的完整组合。

#### Scenario: MVP Pipeline 描述有效
- **WHEN** 描述符包含 Vertex/Fragment Shader、三角形拓扑和匹配 Swapchain 的 color format
- **THEN** Device 返回有效 Graphics Pipeline

#### Scenario: 缺少 Fragment Shader
- **WHEN** MVP Pipeline 描述符没有 Fragment Shader
- **THEN** 创建返回 InvalidPipelineDescription

### Requirement: Pipeline 绑定
Command List SHALL 允许在记录状态绑定有效 Graphics Pipeline，并拒绝属于其他 Device 或已销毁的 Pipeline。

#### Scenario: 绑定有效 Pipeline
- **WHEN** 记录中的 Command List 绑定同一 Device 创建的 Pipeline
- **THEN** 后端记录一次 Pipeline bind 命令

### Requirement: Pipeline 生命周期
Shader Module 和 Graphics Pipeline MUST 由 Device 管理且各自只销毁一次，Pipeline 创建完成后不依赖调用方 SPIR-V 内存继续存活。

#### Scenario: 释放源码字节
- **WHEN** Pipeline 创建成功后调用方释放 SPIR-V 输入内存
- **THEN** Pipeline 仍可安全绑定和使用
