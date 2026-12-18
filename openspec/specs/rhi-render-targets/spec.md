# rhi-render-targets Specification

## Purpose

颜色与深度附件由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 颜色与深度描述

命令接口 SHALL 支持至少一个颜色附件、可选深度附件，以及每个附件的 load/store 和 clear 值。

#### Scenario: 离屏颜色和深度清除

- **WHEN** 使用同尺寸单 mip 的 RGBA8 和 D32Float 视图开启渲染并清除
- **THEN** 两个附件都提交正确的 clear 参数，能成功结束渲染

### Requirement: 附件兼容性

渲染前 MUST 检查用量、aspect、有效区域和与 pipeline 的附件格式签名。

#### Scenario: 颜色或深度不匹配

- **WHEN** 用 D32Float 视图作为颜色附件，或绑定深度格式不匹配的 pipeline
- **THEN** 返回 InvalidArgument 或 InvalidPipelineDescription，未记录不合法的原生命令

### Requirement: 保留现有绘制入口

现有交换链三角形 SHALL 继续通过原 BeginRendering 路径正常运行，离屏路径 SHALL 接收应用保证的附件使用顺序。

#### Scenario: 窗口与离屏共存

- **WHEN** 先运行 Sandbox 三角形，再创建离屏颜色和深度并记录清除
- **THEN** Sandbox 完成既定帧数，离屏清除无 Validation error
