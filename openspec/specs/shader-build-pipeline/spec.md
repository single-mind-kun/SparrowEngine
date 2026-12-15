# shader-build-pipeline Specification

## Purpose

为 MVP 提供可复现且支持增量构建的 GLSL 到 SPIR-V 编译流程，并让 Shader 错误在构建阶段清晰失败。

## Requirements

### Requirement: Shader 编译
构建系统 SHALL 使用 Vulkan SDK 提供的编译器把已声明的 Vertex 和 Fragment Shader 编译为 SPIR-V 产物。

#### Scenario: 编译有效 Shader
- **WHEN** 开发者构建 Shader target 且源码有效
- **THEN** 每个源码生成对应 stage 的非空 SPIR-V 文件

#### Scenario: Shader 编译器缺失
- **WHEN** 配置阶段找不到要求的 Shader 编译器
- **THEN** 配置失败并明确指出缺失工具和来源依赖

### Requirement: 增量依赖
Shader 产物 MUST 依赖对应源码和显式 include，使未变化源码不重复编译而变化源码会触发重编译。

#### Scenario: 无变化重复构建
- **WHEN** 连续两次构建且 Shader 源码与 include 均未变化
- **THEN** 第二次构建不重新生成 SPIR-V

#### Scenario: 修改 Shader 源码
- **WHEN** 一个 Shader 源文件内容变化
- **THEN** 下一次构建重新生成对应 SPIR-V 且其他无关 Shader 不被强制重编译

### Requirement: 编译诊断
Shader 编译失败 MUST 使构建失败，并报告源文件、stage 和编译器诊断文本。

#### Scenario: Shader 语法错误
- **WHEN** Shader 包含语法错误
- **THEN** 构建返回非零状态并输出错误文件和行号

### Requirement: 稳定产物路径
Debug 和 Release SHALL 从相同 Shader 输入生成按资源布局可定位的 SPIR-V 产物，且运行时不依赖源码绝对路径。

#### Scenario: 两种配置构建 Shader
- **WHEN** 分别构建 Debug 和 Release Shader target
- **THEN** 两种配置都能在约定运行时资源目录找到对应 SPIR-V
