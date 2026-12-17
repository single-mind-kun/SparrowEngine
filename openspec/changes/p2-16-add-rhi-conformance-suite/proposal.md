# Proposal

## Why

Phase 2 的独立测试需要汇入同一契约矩阵，避免 Fake 和 Vulkan 静默分歧。

## What Changes

- **共享契约矩阵**。测试套件应以同一组 case 运行 Fake 与 Vulkan，覆盖 Phase 2 已公开的有效和错误路径。
- **环境与能力区分**。Vulkan 路径应区分可选功能缺失与环境/行为失败，并在 Validation error 时失败。
- **阶段验证入口**。Phase 2 最终验证应提供 Debug/Release、CPU/GPU conformance、旧 Sandbox 与安装消费者的可复现证据。

## Capabilities

### New Capabilities

- `rhi-conformance-suite` 提供Fake 与 Vulkan 契约测试的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C03、P2.C06、P2.C07、P2.C08、P2.C09、P2.C10、P2.C11、P2.C12、P2.C13、P2.C14、P2.C15，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Tests/RHI/ConformanceCases.h`、`Tests/RHI/FakeConformance.cpp`、`Tests/Backends/Vulkan/VulkanConformance.cpp`、`Tests/CMakeLists.txt`。详细文件与测试见 [Superpowers 实施计划](../../../docs/superpowers/plans/2026-12-17-p2-16-add-rhi-conformance-suite.md)。
