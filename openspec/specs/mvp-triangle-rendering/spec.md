# mvp-triangle-rendering Specification

## Purpose

通过公共 Platform、RHI 和 Renderer 接口持续绘制可见 RGB 三角形，证明 Phase 1 的端到端渲染链路和模块边界成立。

## Requirements

### Requirement: 可见三角形
Sandbox SHALL 在窗口中清除背景并绘制一个由三个不同顶点颜色插值形成的三角形。

#### Scenario: 启动 Sandbox
- **WHEN** 用户在支持的 Vulkan 环境启动 Sandbox
- **THEN** 窗口在有限时间内显示非空背景上的 RGB 三角形

#### Scenario: 连续多帧呈现
- **WHEN** Sandbox 连续运行至少 300 帧且窗口未关闭
- **THEN** 每个可呈现帧都提交一次三角形绘制且应用不崩溃

### Requirement: 公共接口组装
Application 层 MUST 只通过 Platform、RHI 和 Renderer 公共接口创建渲染链路，不包含或转换 Vulkan 原生类型。

#### Scenario: 编译 Application 公共代码
- **WHEN** 架构测试扫描并编译 Sandbox 源码
- **THEN** 源码不包含 Vulkan 头文件、`Vk` 类型或具体 Vulkan Backend 类

### Requirement: 绘制命令序列
Renderer MUST 在一帧中绑定 MVP Graphics Pipeline 和 Vertex Buffer，并记录一次三顶点 Draw。

#### Scenario: Fake RHI 绘制测试
- **WHEN** Renderer 使用 Fake RHI 执行一个三角形帧
- **THEN** 调用记录包含 pipeline bind、vertex buffer bind 和 `Draw(3, 1)` 的合法顺序

### Requirement: 正常关闭
Sandbox SHALL 在收到窗口关闭请求或固定帧数到达时完成 GPU 工作并按依赖逆序释放资源。

#### Scenario: 用户关闭窗口
- **WHEN** 用户请求关闭 Sandbox 窗口
- **THEN** 应用退出码为零且 Validation 日志没有对象生命周期错误
