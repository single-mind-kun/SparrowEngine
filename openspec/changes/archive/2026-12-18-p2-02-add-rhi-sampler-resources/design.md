# Design

## Context

`VulkanDeviceApi.h` 已通过 features2 获取设备特性，`IDevice` 尚无 sampler factory。 直接前置为 Phase 1 基线。

## Goals / Non-Goals

**Goals**

- 交付采样参数。
- 交付各向异性限制。
- 交付采样器生命周期。

**Non-Goals**

- 纹理视图和 descriptor set 分别由 C01、C06 管理。

## Decisions

Sampler 与纹理解耦。各后端共用描述符校验，Vulkan 在设备创建时选择性启用各向异性并检查限制，能力不够的适配器继续支持普通采样。

- **采样参数**。Filter 枚举支持 nearest/linear；AddressMode 支持 repeat、mirror、clamp-to-edge；默认 nearest/clamp-to-edge；显式校验全部枚举和有限值。
- **各向异性限制**。maxAnisotropy=1 表示关闭；小于 1、非有限值或超过已启用设备限制返回 InvalidArgument。
- **采样器生命周期**。沿用 Device factory 和创建失败注入，记录设备身份供 C06 使用，vkCreateSampler 失败时不产生 wrapper。

## Risks / Trade-offs

- 把 anisotropy 设为可选特性，避免设备选择因非 MVP 必需能力收窄。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
