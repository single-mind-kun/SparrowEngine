# Design

## Context

`TransitionColorAttachment(void*, bool)` 仅适用于交换图像，`QueueSubmitDesc` 已提供提交边界。 直接前置为 P2.C03、P2.C08。

## Goals / Non-Goals

**Goals**

- 交付显式状态转换。
- 交付提交状态事务。
- 交付呈现与上传迁移。

**Non-Goals**

- 首版通过 graphics queue 交付显式屏障；渲染图自动推导和跨队列 transfer 留待后续阶段。

## Decisions

按 graphics queue 的提交顺序维护资源状态。CommandList 保存局部状态差分，Submit 校验起始状态，直到原生提交成功才合并。使用 Vulkan 同步 2 映射，作为 Phase 2 的 Vulkan 适配条件。

- **显式状态转换**。状态覆盖 Undefined、CopySrc/Dst、VertexRead、ConstantRead、ShaderRead、StorageReadWrite、ColorAttachment、DepthAttachment、Present。Buffer 首版整资源跟踪，Texture 以 mip/layer 为键；使用合法资源 usage 检查。
- **提交状态事务**。在队列锁内按列表顺序模拟合并，拒绝过期的首个 before，再 submit，成功才提交 delta；把访问 mask、stage 和 layout 封装在私有映射。
- **呈现与上传迁移**。新增交换图像的 typed 借用引用，旧 TransitionColorAttachment 转译到相同状态跟踪；C08 上传和 C03 离屏 fixture 改用公开 barrier，同状态写转写仍需要相应访问依赖。

## Risks / Trade-offs

- 把两条命令列表对同一子资源的冲突放入提交测试，防止仅单列表时正确。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
