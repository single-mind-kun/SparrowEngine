# Proposal

## Why

RHI 核心契约和 GLFW 窗口后端就绪后，需要一个 Vulkan 后端入口来建立 Instance、调试诊断和窗口 Surface。该能力必须封装 Vulkan 细节，并在初始化失败时返回可诊断错误。

## What Changes

- 建立 `sparrow_backend_vulkan` target 和 Vulkan Backend 工厂入口。
- 创建和销毁 Vulkan Instance，并验证必需扩展与层。
- Debug 配置支持 Validation Layer 和 Debug Messenger。
- 从 `NativeWindowHandle` 创建和销毁 Vulkan Surface。
- 增加无 Surface 的 Instance 集成测试和本机 Surface smoke test。

## Capabilities

### New Capabilities

- `vulkan-instance-surface`: 定义 Vulkan 后端初始化、调试消息和窗口 Surface 生命周期行为。

### Modified Capabilities

无。

## Impact

- 新增 Vulkan Backend 模块并迁移现有 Instance/Surface 代码。
- Vulkan 类型仅存在于 Backend 私有或明确的后端内部接口。
- P1.C07 依赖本 capability。
