# Spec Delta

## Purpose

设备能力查询由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## ADDED Requirements

### Requirement: 能力和限制

逻辑设备 SHALL 报告实际启用的功能与可用于校验资源的 limits，并保留原 AdapterInfo 筛选行为。

#### Scenario: 已报告但未启用的特性

- **WHEN** 物理设备支持可选特性但创建设备时未启用
- **THEN** Adapter 可以报告候选，逻辑设备查询给出 false

### Requirement: 格式能力

查询 SHALL 区分 sampled、storage、color/depth attachment、copy 用量组合以及不支持的格式。

#### Scenario: 同格式区分用途

- **WHEN** 查询 RGBA8 sRGB 的 sampled 与 storage
- **THEN** 在支持采样的设备上 sampled 返回可用，storage 返回不可用；未知格式返回 Unsupported

### Requirement: 查询与创建一致

相同设备的资源创建与查询 MUST 对描述符支持给出一致判断。

#### Scenario: 设备限制变化

- **WHEN** 用 Fake 设备注入不同最大纹理尺寸与常量对齐，查询后尝试越界描述符
- **THEN** 两个校验入口都应用注入限制；查询过程中不创建 GPU 对象
