# Design

## Context

MVP 只需要一个小型 Vertex Buffer。Phase 2 才引入 VMA 和上传队列，本 change 使用显式 Vulkan memory allocation 保留最小行为。

## Goals / Non-Goals

**Goals:** BufferDesc/usage；host-visible 上传；Fake/Vulkan 一致校验；RAII 销毁。

**Non-Goals:** 不支持 Texture、device-local staging、稀疏资源、内存池或异步传输。

## Decisions

1. `BufferDesc` 包含 size、usage flags 和 MemoryAccess；MVP 支持 Vertex 与 Copy 相关最小 flags。
2. RHI Buffer 是不可复制拥有型对象，公开 size/usage，不公开 VkBuffer/VkDeviceMemory。
3. Vulkan 实现选择满足 memory type bits 且 HostVisible 的内存；优先 HostCoherent，否则 upload 后 flush 对齐范围。
4. `Upload(offset, span<byte>)` 做溢出安全边界检查；不暴露长期裸映射指针。
5. Fake Backend 保存字节数组，让契约测试验证数据和错误类别。

## Risks / Trade-offs

- **[Risk] Host-visible Vertex Buffer 性能低** → 三角形数据极小，Phase 2 迁移为 staging/device-local。
- **[Risk] 非 coherent flush 对齐错误** → 依据 nonCoherentAtomSize 对齐并集成测试。
- **[Trade-off] 每 Buffer 独立分配内存** → 简化生命周期，不作为长期分配策略。

## Migration Plan

扩展 RHI/Fake；实现 Vulkan Buffer 和 memory type 选择；加入上传测试；三角形 change 再创建实际顶点资源。
