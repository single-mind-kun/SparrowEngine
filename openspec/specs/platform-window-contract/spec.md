# platform-window-contract Specification

## Purpose

为应用、Renderer 和图形后端提供稳定且不依赖 GLFW/Vulkan 的窗口生命周期、事件、尺寸与原生句柄契约。

## Requirements

### Requirement: 窗口创建与生命周期
Platform SHALL 通过窗口描述符创建窗口，并以明确所有权管理窗口销毁和关闭请求。

#### Scenario: 创建有效窗口
- **WHEN** 调用方提供非零客户区尺寸和非空标题
- **THEN** Platform 返回可用窗口对象及对应逻辑尺寸和 framebuffer 尺寸

#### Scenario: 拒绝无效描述符
- **WHEN** 调用方请求零宽度或零高度窗口
- **THEN** Platform 返回结构化参数错误且不创建窗口对象

### Requirement: 窗口事件
Platform MUST 允许调用方轮询事件，并报告关闭、逻辑尺寸变化和 framebuffer 尺寸变化。

#### Scenario: 用户请求关闭
- **WHEN** 窗口系统报告关闭事件
- **THEN** 窗口关闭状态变为 true 且事件流包含关闭事件

#### Scenario: Framebuffer 尺寸变化
- **WHEN** 窗口 framebuffer 尺寸发生变化
- **THEN** 下一次事件轮询报告新宽高且窗口查询返回相同值

### Requirement: 原生窗口句柄
Platform SHALL 通过带平台标签的 NativeWindowHandle 提供创建图形 Surface 所需的最小原生信息。

#### Scenario: 查询 Windows 原生句柄
- **WHEN** Windows 窗口创建成功后查询 NativeWindowHandle
- **THEN** 返回 Windows 标签和非空实例/窗口句柄，不包含 GLFW 类型

#### Scenario: 句柄平台不匹配
- **WHEN** 调用方按错误平台解释 NativeWindowHandle
- **THEN** 类型检查或显式平台标签阻止静默使用错误字段

### Requirement: 后端无关公共接口
窗口公共头文件 MUST NOT 包含 GLFW 或图形 API 类型。

#### Scenario: CPU-only 编译窗口契约
- **WHEN** 测试仅包含窗口公共头并链接 Fake Window 实现
- **THEN** 编译不需要 GLFW 或 Vulkan SDK
