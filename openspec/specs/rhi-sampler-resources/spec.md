# rhi-sampler-resources Specification

## Purpose

采样器由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 采样参数

设备 SHALL 支持独立 min/mag/mip filter、U/V/W 地址模式以及有限且有序的 LOD 范围。

#### Scenario: LOD 无效

- **WHEN** 最大 LOD 小于最小 LOD，或任一 LOD 为 NaN
- **THEN** 返回 InvalidArgument，未创建 sampler

### Requirement: 各向异性限制

设备 SHALL 对可选各向异性执行能力和数值检查。

#### Scenario: 可选能力关闭

- **WHEN** 请求 8× 各向异性而逻辑设备未启用此特性
- **THEN** 返回 Unsupported，普通采样仍可创建

### Requirement: 采样器生命周期

Sampler SHALL 在合法状态映射到后端参数并拥有底层对象。

#### Scenario: 过滤和寻址独立

- **WHEN** 请求 min nearest、mag linear、U repeat、V clamp 后释放 sampler
- **THEN** Vulkan 参数分别映射，销毁调用发生一次
