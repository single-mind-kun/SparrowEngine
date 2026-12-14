# Proposal

## Why

现有窗口接口只暴露关闭检查、事件轮询和交换缓冲，无法表达 framebuffer 尺寸变化、最小化状态、原生窗口句柄或结构化事件。图形后端和 Renderer 需要一个不依赖 GLFW/Vulkan 的稳定窗口契约。

## What Changes

- 定义后端无关的 Window 描述符、尺寸、状态和事件类型。
- 提供窗口创建、关闭请求、事件轮询和 framebuffer 尺寸查询接口。
- 提供受控的 `NativeWindowHandle`，供图形后端创建 Surface。
- 定义 resize、close 等最小事件传递行为。
- 提供 Fake Window/CPU-only 契约测试，不实现具体 GLFW 事件转换。

## Capabilities

### New Capabilities

- `platform-window-contract`: 定义应用和图形后端可依赖的窗口生命周期、事件、尺寸与原生句柄行为。

### Modified Capabilities

无。

## Impact

- 新增或重构 Platform 公共窗口接口和测试替身。
- 公共接口不得包含 GLFW 或 Vulkan 类型。
- P1.C04 和 P1.C06 依赖本 capability。
