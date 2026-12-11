# Design

## Context

MVP 需要两个简单 GLSL Shader。Vulkan SDK 已是必需依赖，包含 `glslc`，因此无需引入独立编译器包或完整 Shader 工具进程。

## Goals / Non-Goals

**Goals:** CMake 增量编译 GLSL 到 SPIR-V；稳定资源路径；清晰错误；可安装产物。

**Non-Goals:** 不做反射、变体、include 图扫描缓存、HLSL、DXIL 或热重载。

## Decisions

1. Shader 源码位于 `Resource/Shaders`，生成产物位于配置无关的构建资源 staging 目录，并通过 target 复制到每配置运行时 assets。
2. 使用 `find_program` 从 Vulkan SDK 查找 `glslc`；缺失时配置失败。
3. 每个 Shader 使用 `add_custom_command(OUTPUT ...)`，DEPENDS 源文件和显式 include；聚合为 `sparrow_shaders` target。
4. stage 由文件后缀 `.vert`/`.frag` 明确，编译命令开启目标 Vulkan 1.3/SPIR-V 1.6。
5. 运行时只接收相对资源路径；源码绝对路径不编译进应用。

## Risks / Trade-offs

- **[Risk] 多配置同时写同一 SPIR-V** → 产物内容确定且由单独 custom target 生成，复制步骤按配置隔离。
- **[Risk] include 变化未触发** → MVP 显式列出 include；Phase 3 cooker 负责完整依赖扫描。
- **[Trade-off] 使用 GLSL** → 最快完成 Vulkan MVP，跨后端 Shader 在 Phase 7 重新规划。

## Migration Plan

添加 Shader 源码和 CMake helper；配置编译器查找；添加增量/失败测试；让后续 Pipeline 从 staging assets 加载。
