# Proposal

## Why

窗口公共契约需要一个可运行的 Windows 实现，才能为 Vulkan Surface 和 Sandbox 提供真实窗口。现有 GLFW 包装器需要迁移到新契约并正确转换窗口事件与原生句柄。

## What Changes

- 实现 Platform Window 契约的 GLFW 后端。
- 将 GLFW 初始化和终止管理为明确生命周期。
- 转换 close、window resize 和 framebuffer resize 事件。
- 在 Windows 返回受控的原生窗口句柄。
- 增加 GLFW 生命周期测试和本机窗口 smoke test。

## Capabilities

### New Capabilities

- `glfw-window-backend`: 定义 GLFW 如何实现 SparrowEngine 的窗口生命周期、事件和原生句柄契约。

### Modified Capabilities

无。

## Impact

- 重构现有 `SpGLFWwindow` 实现和 Platform 构建依赖。
- 应用继续只依赖窗口公共接口，不直接调用 GLFW。
- P1.C06 依赖本 capability。
