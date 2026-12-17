# Design

## Context

`AdapterInfo` 已有两个 capability flag；`PhysicalDeviceInfo.h` 与 `VulkanDeviceApi.h` 提供后端查询接缝。 直接前置为 Phase 1 基线。

## Goals / Non-Goals

**Goals**

- 交付能力和限制。
- 交付格式能力。
- 交付查询与创建一致。

**Non-Goals**

- 公开字段只覆盖当前 RHI 能力域。

## Decisions

沿用 AdapterInfo 的基本筛选结果，新增逻辑设备快照查询。Vulkan 返回实际启用的功能、限制及针对纹理描述的格式用量支持；早期 C01/C02/C04 内部检查复用同一数据源。

- **能力和限制**。增加 maxTextureDimension、buffer offset/range、maxAnisotropy、graphics timestamp valid bits 与 period；快照与 Vulkan 创建时的 enabled 数据一致。
- **格式能力**。用 format properties 加 image format query 校验 format/usage/dimension 的组合，Fake 返回可注入的确定性矩阵。
- **查询与创建一致**。集中从设备快照读取 limits；将 C01/C02/C04 的 Vulkan 局部查询委托到同一校验路径。

## Risks / Trade-offs

- 区分 adapter 报告与 logical device 启用，避免能力查询接受设备实际无法创建的资源。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../docs/testing/phase-2-verification.md)。
