# Design

## Context

`Buffer.h` 只有 Vertex/CopySrc/CopyDst；C01 提供已校验的图像视图。 直接前置为 P2.C01。

## Goals / Non-Goals

**Goals**

- 交付Sampled 和 Storage Texture View。
- 交付Constant 和 Storage Buffer View。
- 交付视图所有权。

**Non-Goals**

- Descriptor set 写入由 C06 交付。

## Decisions

纹理视图复用 C01 的 ITextureView。新增 IResourceView 区分视图类型，构造时校验并保留后端资源记录；常量和存储的设备 alignment 由后端读取。

- **Sampled 和 Storage Texture View**。定义 SampledTexture 与 StorageTexture 类型；存储视图单 mip；使用设备的 per-format 检查，显式排除首版的 sRGB/depth storage。
- **Constant 和 Storage Buffer View**。追加 BufferUsage::Constant/Storage 并映射 uniform/storage bits；用 size <= bufferSize - offset 防整数回绕；校验两种 descriptor 各自 offset alignment 和 max range。
- **视图所有权**。在 Buffer wrapper 与 ResourceView 间共享内部 allocation 记录；ResourceView 与 texture view 共享视图记录；Vulkan descriptor 写入仍在 C06。

## Risks / Trade-offs

- 同时保留 Buffer 生命周期旧语义和内部已持有记录，避免 dangling view。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
