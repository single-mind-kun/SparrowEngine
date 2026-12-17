# Spec Delta

## Purpose

Shader 反射由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## ADDED Requirements

### Requirement: 入口点反射

Shader Module SHALL 能按入口点返回 descriptor、vertex input 与 push constant 的后端中立元数据。

#### Scenario: 确定性反射

- **WHEN** 反射带两个 descriptor set、location 0/2 与一个 push constant block 的 vertex shader
- **THEN** 返回按 set/binding、location 排序的数据及精确的 offset/size

### Requirement: 不支持与错误诊断

反射 SHALL 区分非法 SPIR-V、无对应入口点和当前不支持的反射类型。

#### Scenario: 非法输入

- **WHEN** 提交截断模块、缺失入口点或 runtime descriptor array
- **THEN** 分别返回 InvalidShaderCode、NotFound 或 Unsupported，不产生部分 metadata

### Requirement: 管线声明一致性

Pipeline SHALL 拒绝与真实 Shader 反射元数据冲突的 layout、顶点输入和 push constant 范围。

#### Scenario: 布局冲突

- **WHEN** vertex shader 在 set 0 binding 2 使用 constant buffer，但 layout 声明 sampler
- **THEN** 返回 InvalidPipelineDescription，错误包含 set、binding 或 location
