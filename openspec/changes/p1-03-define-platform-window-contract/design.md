# Design

## Context

现有 `SpWindow` 接口信息不足，且工厂直接选择 GLFW。Vulkan Surface、resize 和测试替身需要稳定的 Platform contract，但具体 GLFW 行为属于下一 change。

## Goals / Non-Goals

**Goals:** 定义窗口描述符、事件、尺寸、NativeWindowHandle、接口和 Fake Window；公共头无 GLFW/Vulkan。

**Non-Goals:** 不实现 GLFW、输入设备、剪贴板、多窗口管理或图形 Surface。

## Decisions

1. `WindowDesc` 使用客户区宽高、标题和可调整大小标志；无效参数通过 `Result` 返回。
2. `IWindow` 暴露 `PollEvents`、`ShouldClose`、`RequestClose`、逻辑尺寸、framebuffer 尺寸和 NativeWindowHandle。
3. 事件采用 value type 队列，MVP 仅包含 Close、WindowResize、FramebufferResize；不在接口中暴露回调库类型。
4. `NativeWindowHandle` 是按 PlatformTag 区分的窄结构；Windows 字段保存实例和窗口句柄，错误平台访问返回错误。
5. Fake Window 可注入事件并记录调用，用于 RHI/Renderer CPU-only 测试。

## Risks / Trade-offs

- **[Risk] 原生句柄结构未来扩展破坏 ABI** → Phase 1 不承诺稳定 ABI，字段访问集中在 Platform API。
- **[Risk] 逻辑尺寸与 framebuffer 尺寸混淆** → 使用两个显式类型和两类事件。
- **[Trade-off] 事件轮询而非订阅系统** → MVP 更易测试，后续可在上层封装分发。

## Migration Plan

新增 contract 和 Fake；为旧 `SpWindow` 调用提供临时适配；迁移调用点只使用 contract；P1.C04 再替换具体实现。
