# Design

## Context

Window contract/GLFW backend 和 RHI 工厂已经存在。本 change 创建 Vulkan Backend target，只负责 Instance、诊断和 Surface，不提前创建 Device。

## Goals / Non-Goals

**Goals:** RAII 管理 Instance/Debug Messenger/Surface；校验扩展层；从 NativeWindowHandle 创建 Win32 Surface；错误进入 Foundation。

**Non-Goals:** 不选择 Physical Device、不创建 Queue/Swapchain、不向 RHI Public 暴露 Vulkan。

## Decisions

1. `sparrow_backend_vulkan` 依赖 Foundation、Platform、RHI 和 `Vulkan::Vulkan`，原生 handle 保存在 Backend Private。
2. 请求 Vulkan API 1.3；先枚举扩展/层再创建，缺失项返回包含名称的错误。
3. Debug 默认启用 Validation（Release 默认关闭），Debug Messenger 回调只转发日志并累计错误计数，不在回调抛异常。
4. Surface 创建根据 NativeWindowHandle 平台标签分派；Phase 1 仅实现 Win32。
5. 销毁顺序固定为 Surface、Debug Messenger、Instance，所有 handle 销毁后清零。

## Risks / Trade-offs

- **[Risk] Validation Layer 未安装** → Debug 创建返回明确环境错误；可由显式配置关闭验证用于受限环境。
- **[Risk] 回调重入日志系统** → 回调执行最小格式化和线程安全日志调用。
- **[Trade-off] Surface 与 Instance 同一 Backend 对象管理** → 简化 MVP，未来多窗口时再抽离 Surface owner。

## Migration Plan

创建 Backend target/工厂；迁移 Instance 逻辑；加入验证与 Surface；用无 Surface 集成测试和 GLFW Surface smoke 验证；旧类保留到依赖迁移完成。
