# Design

## Context

`VulkanBuffer.cpp` 单独分配 host-visible memory；纹理在 C01 有独立 device-local 分配。 直接前置为 P2.C01、P2.C04。

## Goals / Non-Goals

**Goals**

- 交付分配策略。
- 交付映射与 Flush。
- 交付分配失败与销毁。

**Non-Goals**

- 显存预算 UI 与跨 API 分配器留待后续阶段。

## Decisions

在 Vulkan backend 私有集成固定版本 VMA，静态编入一次并随包携带许可证。共享 device allocation context 保护销毁次序。Fake 通过注入失败验证契约，RHI 保留明确的访问模式。

- **分配策略**。采用 VMA AUTO 策略配合 host access flag；添加 MemoryAccess::GpuOnly，CPU 写走现有 Upload 入口；VMA 仅 Vulkan backend 可见。
- **映射与 Flush**。map、copy、vmaFlushAllocation、unmap，保持旧越界语义，mock 捕获 offset/size，使用 VMA 处理 atom 对齐。
- **分配失败与销毁**。以 backend 私有 allocator facade 提供测试接缝；保留设备拥有对象的契约，停止接受提交后 drain 资源，并按 allocation→allocator→device 顺序收尾。

## Risks / Trade-offs

- 第三方代码必须固定确切版本及来源并可离线构建；切换分配器后用同一组 Buffer 回归查上传语义。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
