# Proposal

## Why

Graphics Pipeline 需要可复现的 SPIR-V 产物，手工编译或直接依赖源码目录无法支持增量构建和安装。MVP 需要一个最小 Shader 构建步骤，但不提前引入完整 Shader 变体与反射系统。

## What Changes

- 定义 MVP Shader 源码目录和产物目录。
- 通过 Vulkan SDK 的 `glslc` 编译 Vertex/Fragment Shader 为 SPIR-V。
- 将 Shader 源文件纳入 CMake 增量依赖。
- 在编译失败时报告具体 Shader 和诊断信息。
- 提供重复构建、源文件变更和错误 Shader 的构建测试。

## Capabilities

### New Capabilities

- `shader-build-pipeline`: 定义 MVP Shader 从源码到版本化 SPIR-V 构建产物的行为。

### Modified Capabilities

无。

## Impact

- 新增 Shader 源码、CMake helper 和生成产物目录。
- 不实现 Shader Reflection、变体缓存或跨后端输出。
- P1.C12 和 P1.C17 依赖本 capability。
