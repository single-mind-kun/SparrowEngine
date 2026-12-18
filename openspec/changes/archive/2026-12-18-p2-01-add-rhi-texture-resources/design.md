# Design

## Context

Phase 1 的 `Device.h` 目前仅提供 Buffer factory；`Swapchain.h` 已提供颜色格式和借用的原生视图。 直接前置为 Phase 1 基线。

## Goals / Non-Goals

**Goals**

- 交付纹理描述符。
- 交付图像视图描述符。
- 交付创建和回收。

**Non-Goals**

- 附件、staging、资源绑定分别由 C03、C08、C06 交付。

## Decisions

保留交换链的 ColorFormat；新增 TextureFormat 与共用的颜色/深度映射。普通纹理拥有图像，视图持有内部纹理引用，销毁顺序为 view、image、memory。先使用 Vulkan device-local 独立分配，C07 替换分配策略。

- **纹理描述符**。以 max(width,height,depth) 的位宽限制 mip；2D 深度为 1，3D 仅一层，cube 正方形且六层；RGBA8 UNORM/SRGB、BGRA8 UNORM/SRGB、D32Float 支持由 backend 按 usage 查询。
- **图像视图描述符**。新增 ITextureView；用 base < total 与 count <= total - base 校验范围，size 为零拒绝；跨设备返回 InvalidHandle。
- **创建和回收**。使用共享后端图像记录；VkImage 创建后选择 device-local memory type，allocate/bind 任一步失败就按逆序回收，Vulkan 失败通过 Result 返回。

## Risks / Trade-offs

- 对 Vulkan 调用做失败注入，覆盖 image memory 绑定失败以及 texture wrapper 早于 view 销毁。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
