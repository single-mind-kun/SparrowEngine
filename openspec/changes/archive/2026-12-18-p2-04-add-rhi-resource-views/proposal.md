# Proposal

## Why

descriptor 写入需要统一表达 sampled/storage texture 与 constant/storage buffer 的访问范围。

## What Changes

- **Sampled 和 Storage Texture View**。设备应验证 texture usage 支持 requested view kind，并拒绝设备不支持的格式与用量组合。
- **Constant 和 Storage Buffer View**。设备应校验 Buffer View 的用量、对齐、设备最大范围与边界。
- **视图所有权**。资源视图应绑定到创建设备，并保持所引用的后端资源存活至视图释放。

## Capabilities

### New Capabilities

- `rhi-resource-views` 提供资源视图的可验收契约。

### Modified Capabilities

- `rhi-buffer-resources` 更新「Buffer 生命周期」需求。

## Impact

- 直接前置为 P2.C01，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/ResourceView.h`、`Core/RHI/Public/Sparrow/RHI/Texture.h`、`Tests/Fakes/RHI/FakeDevice.cpp`、`Core/RHI/Public/Sparrow/RHI/Buffer.h`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-04-add-rhi-resource-views.md)。
