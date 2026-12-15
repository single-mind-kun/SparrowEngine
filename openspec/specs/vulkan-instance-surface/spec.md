# vulkan-instance-surface Specification

## Purpose

为 Vulkan Backend 提供可诊断的 Instance、调试消息和窗口 Surface 生命周期，并通过 RHI 与 Platform 边界隐藏原生对象。

## Requirements

### Requirement: Vulkan Instance 创建
Vulkan Backend SHALL 验证所需 Instance 扩展和可选层，并在全部必需条件满足时创建 Instance。

#### Scenario: 必需扩展可用
- **WHEN** Platform 提供的 Surface 扩展和后端必需扩展均可用
- **THEN** 后端成功创建 Instance 并记录启用的扩展集合

#### Scenario: 必需扩展缺失
- **WHEN** 任一必需 Instance 扩展不可用
- **THEN** 创建失败并返回包含缺失扩展名称的错误

### Requirement: Validation 与调试消息
Debug 配置 SHALL 在 Validation Layer 可用时启用验证和 Debug Messenger，并把错误级消息转发到 Foundation 日志。

#### Scenario: Validation Layer 可用
- **WHEN** Debug 配置初始化且标准 Validation Layer 已安装
- **THEN** 后端启用该层并创建 Debug Messenger

#### Scenario: 收到验证错误
- **WHEN** Debug Messenger 收到错误级验证消息
- **THEN** Foundation 日志记录消息严重级别、类型和文本

### Requirement: Window Surface 创建
Vulkan Backend MUST 从匹配平台的 NativeWindowHandle 创建 Surface，并拒绝空句柄或平台不匹配句柄。

#### Scenario: 创建 Win32 Surface
- **WHEN** 后端收到有效 Win32 NativeWindowHandle
- **THEN** 创建非空 Vulkan Surface 且其生命周期归 Backend 管理

#### Scenario: 原生句柄无效
- **WHEN** NativeWindowHandle 为空或平台标签不匹配
- **THEN** 返回 InvalidNativeHandle 错误且不调用 Surface 创建函数

### Requirement: 逆序销毁
Vulkan Backend MUST 在销毁 Instance 前销毁由其拥有的 Debug Messenger 和 Surface。

#### Scenario: 正常关闭 Backend
- **WHEN** Backend 生命周期结束
- **THEN** Surface 和 Debug Messenger 在 Instance 之前被销毁且不发生重复销毁
