# Proposal

## Why

当前日志能力位于 Platform 并直接暴露 spdlog 类型，错误处理也缺少统一约定，导致后续模块难以在不依赖平台实现的情况下报告失败。RHI、资源和工具链需要先共享一套轻量且后端无关的诊断基础。

## What Changes

- 建立独立的 Foundation target 和公共头文件边界。
- 提供统一日志级别、日志入口、断言和不可达状态处理。
- 提供可表达成功值或结构化错误的 `Result`/`Error` 基础类型。
- 将现有日志实现迁移到 Foundation，并从公共 API 隐藏 spdlog 类型。
- 为错误传播、日志级别过滤和断言策略增加 CPU-only 测试。

## Capabilities

### New Capabilities

- `foundation-diagnostics`: 定义所有运行时模块共享的日志、断言和结构化错误传播行为。

### Modified Capabilities

无。

## Impact

- 新增 Foundation 模块并调整 Platform、Core 和 Sample 的日志依赖。
- 保持现有日志宏的调用意图，但允许为统一命名和错误模型做受控迁移。
- P1.C03 及后续所有 change 依赖本 capability。
