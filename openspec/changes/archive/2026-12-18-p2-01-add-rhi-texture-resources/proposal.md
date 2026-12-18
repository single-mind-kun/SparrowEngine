# Proposal

## Why

当前公用格式只覆盖交换链颜色，普通 GPU 图像无法被后续 attachment、上传和 descriptor 共用。

## What Changes

- **纹理描述符**。设备应校验 2D、2D array、3D、cube 的 extent、layer、mip、格式和 usage。
- **图像视图描述符**。设备应创建限定 mip、layer、aspect 的同格式图像视图并检查资源归属。
- **创建和回收**。设备应返回拥有型纹理和视图，后端创建失败时回收已经创建的对象。

## Capabilities

### New Capabilities

- `rhi-texture-resources` 提供纹理与图像视图的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 Phase 1 基线，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/Texture.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`、`Tests/Fakes/RHI/FakeRhiObjects.h`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-01-add-rhi-texture-resources.md)。
