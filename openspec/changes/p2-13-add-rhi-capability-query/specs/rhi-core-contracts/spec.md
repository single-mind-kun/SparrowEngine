# Spec Delta

## MODIFIED Requirements

### Requirement: 能力查询

RHI SHALL 在创建设备前提供 Adapter capability 查询，并允许逻辑设备报告已启用的 feature、limit 和设备格式用量支持。

#### Scenario: 查询 Fake Adapter
- **WHEN** 测试枚举 Fake Backend 的 Adapter
- **THEN** 返回稳定的名称、后端类型和预配置 capability

#### Scenario: 查询逻辑设备
- **WHEN** 上层查询物理设备具备但逻辑设备未启用的特性
- **THEN** 逻辑设备报告未启用，并仍能查询其他功能和 limits
