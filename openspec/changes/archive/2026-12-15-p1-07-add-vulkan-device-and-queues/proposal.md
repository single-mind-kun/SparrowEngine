# Proposal

## Why

Vulkan Instance 和 Surface 只能提供后端入口，实际渲染还需要选择满足要求的 Physical Device、创建 Logical Device 并获得图形与呈现 Queue。现有设备选择逻辑需要纳入 RHI 生命周期和错误模型。

## What Changes

- 枚举并评估 Vulkan Physical Device。
- 验证图形、呈现 Queue Family 和必需 Device Extension。
- 创建 Logical Device 和所需 Queue。
- 通过 RHI Device/Queue 接口隐藏 Vulkan handle。
- 增加设备选择、无可用设备和 Queue 能力集成测试。

## Capabilities

### New Capabilities

- `vulkan-device-queues`: 定义 Vulkan 设备选择、逻辑设备创建和图形/呈现队列获取行为。

### Modified Capabilities

无。

## Impact

- 迁移现有 `SpVKDevice`、`SpVKQueue` 和 Physical Device 选择逻辑。
- P1.C08、P1.C09 依赖本 capability。
