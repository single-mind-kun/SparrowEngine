# Design

## Context

GLSL 经已有 CMake 规则生成 SPIR-V；`GraphicsPipelineDesc` 当前显式接收顶点属性和绑定。 直接前置为 P2.C05。

## Goals / Non-Goals

**Goals**

- 交付入口点反射。
- 交付不支持与错误诊断。
- 交付管线声明一致性。

**Non-Goals**

- 自动派生 layout 和 Shader 变体 cooker 留在后续阶段。

## Decisions

在 Vulkan SPIR-V 实现私有集成固定版本反射库，通过 RHI 返回只读元数据。应用仍声明 vertex binding/stride 和 pipeline layout，反射用于对照而非推导物理布局。

- **入口点反射**。metadata 深拷贝反射结果；忽略 builtin 输入；记录 stage、count、kind 和 size；对 entry point 缓存只读结果。
- **不支持与错误诊断**。固定依赖版本、许可和离线构建；在调用解析库前做字、magic 与长度检查；测试 shader 通过既有 CMake shader helper 编译。
- **管线声明一致性**。用同一 RHI 校验函数比较 stage visibility、kind、count、location/format 和 push constant range 覆盖；Fake 注入 metadata 模拟一致性；不把反射 location 当成应用 buffer offset。

## Risks / Trade-offs

- 规范化反射条目，并保留应用提供的 vertex offset/stride，防止从 shader location 推导内存布局。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../docs/testing/phase-2-verification.md)。
