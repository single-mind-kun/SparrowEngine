# Design

## Context

P1.C03 提供窗口 contract。本 change 把现有 GLFW 包装迁移为 contract 实现，并保留 GLFW 为 Platform 私有依赖。

## Goals / Non-Goals

**Goals:** 管理 GLFW 生命周期、创建无客户端 API 窗口、转换事件、返回 Win32 NativeWindowHandle。

**Non-Goals:** 不创建 Vulkan Surface、不处理键鼠输入、不支持 Linux/macOS 原生句柄。

## Decisions

1. 使用进程内受控 GLFW runtime，对初始化和活动窗口计数负责；首窗初始化、末窗释放。
2. 窗口设置 `GLFW_CLIENT_API=GLFW_NO_API`，避免隐式 OpenGL context。
3. GLFW user pointer 指向实现对象；回调只更新缓存尺寸并压入 PlatformEvent。
4. Windows 通过 `glfwGetWin32Window` 和当前模块实例形成 NativeWindowHandle；GLFW 头只存在于 Private。
5. 本机 smoke test 创建隐藏或短生命周期窗口，不创建 GPU 对象；Fake 测试继续覆盖纯契约。

## Risks / Trade-offs

- **[Risk] 多窗口销毁顺序破坏 GLFW runtime** → 由共享 runtime 计数并测试首/末窗口边界。
- **[Risk] CI 无桌面会话** → GLFW smoke 标记 integration，不与 unit 测试混跑。
- **[Trade-off] Phase 1 只实现 Windows 原生句柄** → 其他平台在 Phase 7 独立 change 实现。

## Migration Plan

实现 GLFWWindow；把旧工厂转为新后端工厂；迁移事件轮询和句柄查询；删除公共 GLFW include；运行 unit 与窗口 smoke。
