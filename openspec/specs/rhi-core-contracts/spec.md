# rhi-core-contracts Specification

## Purpose

为 Renderer 和资源系统提供图形 API 无关的设备、队列、资源句柄、工厂与错误契约，并允许无 GPU 的 Fake Backend 验证。

## Requirements

### Requirement: 后端选择与工厂
RHI SHALL 通过后端枚举和创建描述符选择实现，并以 Result 返回成功对象或结构化错误。

#### Scenario: 创建已注册后端
- **WHEN** 调用方请求已注册且环境可用的图形后端
- **THEN** 工厂返回对应 RHI 实例且不暴露后端原生类型

#### Scenario: 请求不支持的后端
- **WHEN** 调用方请求当前构建未包含的后端
- **THEN** 工厂返回 UnsupportedBackend 错误且不创建部分对象

### Requirement: 明确对象所有权
RHI MUST 通过不可复制的拥有型对象或显式 Handle 表达图形对象生命周期，并保证父对象不会在仍有有效子对象时被静默销毁。

#### Scenario: 移动拥有型对象
- **WHEN** 调用方移动一个 RHI 拥有型对象
- **THEN** 新对象获得唯一所有权且原对象变为无效但可安全析构状态

#### Scenario: 无效 Handle
- **WHEN** 调用方把无效 Handle 传给需要有效对象的操作
- **THEN** 操作返回 InvalidHandle 错误而不是访问后端对象

### Requirement: 能力查询
RHI SHALL 提供最小 Adapter/Device capability 查询，使上层可以在创建设备前判断所需能力。

#### Scenario: 查询 Fake Adapter
- **WHEN** 测试枚举 Fake Backend 的 Adapter
- **THEN** 返回稳定的名称、后端类型和预配置 capability

### Requirement: Fake Backend
RHI MUST 提供不访问窗口系统或 GPU 的 Fake Backend，并记录对象创建、命令和销毁顺序供测试断言。

#### Scenario: CPU-only 生命周期测试
- **WHEN** 测试使用 Fake Backend 创建并销毁最小 RHI 对象图
- **THEN** 所有操作在无 GPU 环境完成且调用记录顺序可验证

### Requirement: 后端类型隔离
RHI 公共头文件 MUST NOT 包含 Vulkan、D3D12、Metal 或 GLFW 类型。

#### Scenario: 独立编译 RHI 公共头
- **WHEN** CPU-only consumer 仅包含 RHI 公共 include 目录
- **THEN** 编译不要求任何具体图形 SDK 头文件
