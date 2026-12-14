# glfw-window-backend Specification

## Purpose

提供符合 Platform 窗口契约的 GLFW 实现，使 Windows 应用能够获得真实窗口、事件和创建图形 Surface 的原生句柄。

## Requirements

### Requirement: GLFW 生命周期
GLFW 后端 MUST 在首个窗口创建前初始化 GLFW，并在最后一个后端资源释放后安全终止 GLFW。

#### Scenario: 创建首个窗口
- **WHEN** 进程中尚未初始化 GLFW 且调用方创建窗口
- **THEN** 后端先成功初始化 GLFW 再创建窗口

#### Scenario: 初始化失败
- **WHEN** GLFW 初始化或窗口创建失败
- **THEN** 后端返回结构化错误且不留下部分初始化的窗口对象

### Requirement: 事件转换
GLFW 后端 SHALL 将 GLFW 关闭、逻辑尺寸和 framebuffer 尺寸回调转换为 Platform 窗口事件。

#### Scenario: GLFW framebuffer 回调
- **WHEN** GLFW 报告新的 framebuffer 宽高
- **THEN** Platform 事件队列产生对应 framebuffer resize 事件且查询值同步更新

#### Scenario: GLFW close 回调
- **WHEN** GLFW 报告窗口关闭请求
- **THEN** Platform 窗口关闭状态和关闭事件都可被应用观察

### Requirement: Windows 原生句柄
Windows GLFW 后端 SHALL 返回可用于创建 Vulkan Surface 的 Win32 原生窗口信息，同时保持 GLFW 类型私有。

#### Scenario: 查询后端原生句柄
- **WHEN** Windows GLFW 窗口创建成功后请求 NativeWindowHandle
- **THEN** 返回非空 Win32 实例和窗口句柄

### Requirement: 无图形 API 窗口运行
GLFW 后端 MUST 能在不创建 Vulkan Instance、Device 或 Swapchain 的情况下完成窗口创建、事件轮询和销毁。

#### Scenario: 窗口 smoke test
- **WHEN** 测试创建窗口、轮询至少一次事件并立即销毁窗口
- **THEN** 测试正常退出且不创建任何 GPU 对象
