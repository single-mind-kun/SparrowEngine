# Spec Delta

## MODIFIED Requirements

### Requirement: 设备适用性检查

Vulkan Backend MUST 只选择同时满足必需 Device Extension、图形队列、呈现队列、Surface 支持及已启用 synchronization2 能力的 Physical Device。

#### Scenario: 选择满足要求的设备
- **WHEN** 至少一个 Physical Device 满足全部要求，包括支持 synchronization2
- **THEN** 后端按确定性评分选择一个设备并记录其名称和能力

#### Scenario: 没有适用设备
- **WHEN** 所有 Physical Device 都缺少至少一项必需能力
- **THEN** 创建失败并返回汇总每个候选不适用原因的错误
