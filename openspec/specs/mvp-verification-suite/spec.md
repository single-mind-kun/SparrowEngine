# mvp-verification-suite Specification

## Purpose

为 Phase 1 提供可重复的 CPU、架构、Vulkan 集成和端到端 smoke 验证门禁，并用明确标签区分运行环境要求。

## Requirements

### Requirement: 分层测试标签
CTest SHALL 使用 `unit`、`architecture`、`integration`、`gpu` 和 `smoke` 标签组织测试，使 CPU-only 测试可独立运行。

#### Scenario: 运行 CPU-only 测试
- **WHEN** 开发者按标签运行 unit 和 architecture 测试
- **THEN** 测试不创建窗口或 Vulkan Device 且全部在无 GPU 环境可执行

#### Scenario: 运行 GPU 测试
- **WHEN** 开发者在支持 Vulkan 的本机环境按 gpu 标签运行测试
- **THEN** 只执行明确要求窗口或 GPU 的集成测试

### Requirement: 后端泄漏检查
验证套件 MUST 检查 RHI 和 Application 公共边界不包含 Vulkan 头文件、原生类型或具体 Backend 类。

#### Scenario: 扫描公共边界
- **WHEN** architecture 测试扫描 RHI 公共头和 Sandbox 源码
- **THEN** 未发现受禁止的 Vulkan include、`Vk` 类型或具体 Vulkan 类引用

### Requirement: 固定帧数 Smoke 模式
Sandbox SHALL 支持命令行指定运行帧数，并在达到帧数后正常关闭且返回可检查退出码。

#### Scenario: 运行 300 帧
- **WHEN** smoke test 以 300 帧参数启动 Sandbox
- **THEN** 应用完成 300 个帧循环后在超时前以零退出码结束

### Requirement: Validation 错误门禁
GPU smoke test MUST 捕获 Vulkan Validation 错误级消息，并在出现任一错误时失败。

#### Scenario: 无验证错误
- **WHEN** Debug Sandbox 完成固定帧数运行且没有 Validation error
- **THEN** GPU smoke test 通过并报告零错误

#### Scenario: 捕获验证错误
- **WHEN** 运行期间收到至少一条 Validation error
- **THEN** GPU smoke test 返回非零状态并保留错误文本

### Requirement: Phase 1 聚合验证
验证套件 SHALL 提供一个文档化流程，依次完成 Debug/Release 构建、CPU 测试和本机 GPU smoke test。

#### Scenario: 执行完整 MVP 验证
- **WHEN** 开发者在满足环境要求的机器运行聚合流程
- **THEN** 任一构建或测试失败都会使整体结果失败并指出失败阶段
