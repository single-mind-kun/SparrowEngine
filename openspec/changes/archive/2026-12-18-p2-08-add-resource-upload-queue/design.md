# Design

## Context

`IBuffer::Upload` 已支持 CPU 到 host-visible Buffer 的直接写入；现有 queue 支持提交和 fence。 直接前置为 P2.C07。

## Goals / Non-Goals

**Goals**

- 交付上传批次与范围。
- 交付Staging 与批量提交。
- 交付上传失败恢复。

**Non-Goals**

- 首版共用图形队列并上传单 mip、单 layer 区域。

## Decisions

上传队列复用 graphics queue，以 fence ticket 跟踪批次；本 change 使用后端私有 copy/layout 录制，C09 用统一 barrier 模型替换。初始纹理只上传单 mip 单 layer 的无压缩区域，staging 字节和目标引用保留至完成。

- **上传批次与范围**。加入 EnqueueBuffer、EnqueueTexture、Submit、Poll 接口；校验 CopyDst 与设备归属；使用减法界限和检查过的乘法；如 Vulkan buffer copy 有对齐约束，由 RHI 明确拒绝非法参数。
- **Staging 与批量提交**。按 alignment 拼接 staging 切片并统一 flush，录制 buffer/texture copy；纹理首次上传由 Undefined 到 TransferDst，再到明确的最终用途。
- **上传失败恢复**。先创建所有临时对象再提交；仅在 Submit 成功后从 pending 移到 in-flight；销毁前等待 in-flight，fence 完成后才清理 staging 与目标引用。

## Risks / Trade-offs

- 上传失败与 GPU 尚未完成采用不同的所有权状态，防止提前释放 staging。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
