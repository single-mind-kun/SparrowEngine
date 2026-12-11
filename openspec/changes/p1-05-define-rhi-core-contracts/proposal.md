# Proposal

## Why

当前 Sample 直接构造和转换 Vulkan 类型，Renderer 无法在不依赖 Vulkan 的情况下工作或测试。需要先建立最小、图形 API 无关的 RHI 核心契约和 Fake Backend，再逐步接入 Vulkan 实现。

## What Changes

- 定义 Graphics Backend、Adapter、Device、Queue、资源句柄和描述符的核心类型。
- 定义后端无关的 RHI 工厂和对象生命周期约定。
- 建立统一 `Result` 错误返回和 capability 查询入口。
- 提供 Fake RHI Backend，用于 CPU-only 契约和 Renderer 测试。
- 建立 `sparrow_rhi` target，公共头文件禁止出现 Vulkan 类型。

## Capabilities

### New Capabilities

- `rhi-core-contracts`: 定义 Renderer 和资源系统依赖的后端无关图形对象、工厂、生命周期与错误行为。

### Modified Capabilities

无。

## Impact

- 新增 Core/RHI 模块、Fake Backend 和契约测试。
- 不实现 Vulkan Device、Swapchain 或 Command List；这些由后续 change 完成。
- P1.C06、P1.C07 及后续 RHI change 依赖本 capability。
