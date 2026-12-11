# Proposal

## Why

单个手工运行的三角形不足以证明 MVP 架构可持续。需要一套分层验证，把 CPU-only 契约、模块依赖、Vulkan 集成、Validation Layer 和应用 smoke test 组合成可重复的完成门禁。

## What Changes

- 按 `unit`、`architecture`、`integration`、`gpu`、`smoke` 标签组织 CTest。
- 验证公共头文件和 Application 不泄漏 Vulkan 类型。
- 聚合 Fake RHI、Window、Vulkan Backend 和 Renderer 测试。
- 提供固定帧数的 Sandbox smoke 模式和可检查退出码。
- 捕获 Vulkan Validation error，并将其转换为测试失败。

## Capabilities

### New Capabilities

- `mvp-verification-suite`: 定义 Phase 1 的 CPU、架构、GPU 和端到端验证门禁及失败报告行为。

### Modified Capabilities

无。

## Impact

- 新增测试聚合、标签、Sandbox 自动退出参数和验证日志处理。
- GPU 测试与普通 CPU 测试明确分离。
- P1.C17 依赖本 capability。
