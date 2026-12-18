# vulkan-device-queues Specification

## Purpose

在 Vulkan Instance 与 Surface 上选择满足 MVP 要求的物理设备，并创建可通过 RHI 使用的逻辑设备、图形队列和呈现队列。

## Requirements

### Requirement: 设备适用性检查

Vulkan Backend MUST 只选择同时满足必需 Device Extension、图形队列、呈现队列、Surface 支持及已启用 synchronization2 能力的 Physical Device。

#### Scenario: 选择满足要求的设备
- **WHEN** 至少一个 Physical Device 满足全部要求，包括支持 synchronization2
- **THEN** 后端按确定性评分选择一个设备并记录其名称和能力

#### Scenario: 没有适用设备
- **WHEN** 所有 Physical Device 都缺少至少一项必需能力
- **THEN** 创建失败并返回汇总每个候选不适用原因的错误

### Requirement: Queue Family 选择
Vulkan Backend SHALL 选择支持图形和呈现的 Queue Family，并允许二者来自同一或不同 Family。

#### Scenario: 共享 Queue Family
- **WHEN** 一个 Queue Family 同时支持图形和呈现
- **THEN** 后端只为该 Family 请求所需 Queue 且两个 RHI Queue 可引用正确原生队列

#### Scenario: 分离 Queue Family
- **WHEN** 图形和呈现只能由不同 Queue Family 提供
- **THEN** 后端为两个 Family 创建队列并保留各自能力标签

### Requirement: Logical Device 创建
Vulkan Backend MUST 使用已验证的扩展和 Queue 创建 Logical Device，并在失败时返回 Vulkan 错误上下文。

#### Scenario: Device 创建成功
- **WHEN** 所选 Physical Device 和 Queue 请求有效
- **THEN** 返回可用 RHI Device、Graphics Queue 和 Present Queue

### Requirement: Device 生命周期
Vulkan Backend MUST 在销毁 Logical Device 前等待或明确完成所有由其管理的工作，并在其后销毁 Queue 包装对象。

#### Scenario: 正常关闭 Device
- **WHEN** Device 生命周期结束且仍可能存在已提交工作
- **THEN** 后端完成安全同步后销毁 Device，且不再允许 Queue 操作
