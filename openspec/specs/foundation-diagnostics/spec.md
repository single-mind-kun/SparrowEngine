# foundation-diagnostics Specification

## Purpose

为 SparrowEngine 所有运行时模块提供不依赖平台和图形后端的统一日志、断言与结构化错误传播契约。

## Requirements

### Requirement: 后端无关日志
Foundation SHALL 提供统一日志级别和格式化日志入口，公共调用方不得依赖具体日志库类型。

#### Scenario: 记录带上下文的日志
- **WHEN** 模块提交日志级别、消息和源位置
- **THEN** 日志系统输出包含对应级别、消息和源位置的记录

#### Scenario: 过滤低级别日志
- **WHEN** 当前最小日志级别高于一条待记录消息的级别
- **THEN** 日志系统不向 sink 输出该消息

### Requirement: 结构化错误传播
Foundation MUST 提供可携带错误码、消息和可选上下文的错误类型，以及表达成功值或错误的 Result 类型。

#### Scenario: 返回成功值
- **WHEN** 操作成功并返回 Result
- **THEN** 调用方可以读取成功值且 Result 不包含错误

#### Scenario: 传播失败
- **WHEN** 下层操作返回结构化错误
- **THEN** 上层可以在不抛出异常的情况下保留错误码、消息和上下文

### Requirement: 断言策略
Foundation SHALL 提供 Debug 断言和不可达状态入口，并保证 Release 构建不会依赖断言执行正常控制流。

#### Scenario: Debug 断言失败
- **WHEN** Debug 构建中的断言条件为 false
- **THEN** 系统记录失败表达式和源位置并终止当前调试执行

#### Scenario: Release 正常路径
- **WHEN** Release 构建执行不触发错误的正常路径
- **THEN** 程序结果不依赖断言副作用

### Requirement: 公共诊断边界
Foundation 公共头文件 MUST NOT 暴露 spdlog、Vulkan、GLFW 或其他后端专用类型。

#### Scenario: 独立编译公共诊断头
- **WHEN** CPU-only 测试仅使用 Foundation 公共 include 路径编译诊断 API
- **THEN** 编译不需要 Platform、Vulkan 或 GLFW 头文件
