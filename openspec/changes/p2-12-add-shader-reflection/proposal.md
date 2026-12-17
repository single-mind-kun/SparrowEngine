# Proposal

## Why

Pipeline 的 binding 与 vertex input 由调用方手写，和编译结果不一致时需要可定位的检查。

## What Changes

- **入口点反射**。Shader Module应能按入口点返回 descriptor、vertex input 与 push constant 的后端中立元数据。
- **不支持与错误诊断**。反射应区分非法 SPIR-V、无对应入口点和当前不支持的反射类型。
- **管线声明一致性**。Pipeline应拒绝与真实 Shader 反射元数据冲突的 layout、顶点输入和 push constant 范围。

## Capabilities

### New Capabilities

- `rhi-shader-reflection` 提供Shader 反射的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C05，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/ShaderReflection.h`、`Core/RHI/Public/Sparrow/RHI/ShaderModule.h`、`Core/Backends/Vulkan/Private/VulkanShaderModule.cpp`、`Core/Backends/Vulkan/Private/VulkanShaderReflection.cpp`。详细文件与测试见 [Superpowers 实施计划](../../../docs/superpowers/plans/2026-12-17-p2-12-add-shader-reflection.md)。
