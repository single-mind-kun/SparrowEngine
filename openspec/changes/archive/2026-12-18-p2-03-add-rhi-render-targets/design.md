# Design

## Context

`RenderingCommands.h` 中的 RenderingTarget 仅有 colorView、clearColor 和 extent。 直接前置为 P2.C01。

## Goals / Non-Goals

**Goals**

- 交付颜色与深度描述。
- 交付附件兼容性。
- 交付保留现有绘制入口。

**Non-Goals**

- 材质、MSAA、Render Graph 由后续阶段交付。

## Decisions

在 BeginRendering 增加 typed attachment 路径，保留 Phase 1 的颜色入口。兼容性校验使用 pipeline 的附件格式签名，颜色和深度映射到 Vulkan dynamic rendering。

- **颜色与深度描述**。新增 RenderingDesc、ColorAttachmentDesc、DepthAttachmentDesc，首版单采样、单 layer，颜色成功场景覆盖至少一个槽。
- **附件兼容性**。pipeline 描述扩展 depth format、depth test/write 和 compare op；旧 colorFormat 规范化为单颜色；验证每一个已选 mip 的尺寸覆盖 render area。
- **保留现有绘制入口**。C03 GPU fixture 在 Vulkan 测试私有层准备附件布局并提交 clear；C09 用公开 barrier 替换 fixture 的原生布局准备。

## Risks / Trade-offs

- 临时的原生布局准备只存在于 Vulkan 测试私有代码，C09 迁移后由 RHI 管理。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"` 为实施期间的改动范围测试。合并使用 `Resources` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
