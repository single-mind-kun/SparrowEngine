# rhi-resource-barriers Specification

## Purpose

资源状态与屏障由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 显式状态转换

Recording 状态下 SHALL 支持 Buffer 和指定 texture mip/layer 范围的显式 before/after 转换。

#### Scenario: 子资源独立

- **WHEN** 把 mip 1 从 CopyDst 转 ShaderRead 并读取 mip 0 的跟踪状态
- **THEN** 只改变 mip 1；错误 before 或越界范围返回错误且整批无副作用

### Requirement: 提交状态事务

队列 MUST 只在后端提交成功后发布状态差分，Reset SHALL 丢弃未提交变更。

#### Scenario: 录制后提交失败

- **WHEN** 提交一条含 transition 的命令列表时注入失败，再按原状态重试
- **THEN** 全局状态保持原值，重试成功后发布新状态

### Requirement: 呈现与上传迁移

MVP 呈现及上传命令 SHALL 与同一状态模型一致。

#### Scenario: 交换图像首次使用与再次使用

- **WHEN** 第一次和再次 Acquire 同一张交换图像，分别录制 attachment 和 present 转换
- **THEN** 首次从 Undefined、再次从 Present 开始，resize 后新图像重新初始化，无 Validation error
