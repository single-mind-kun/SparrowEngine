# Spec Delta

## Purpose

Fake 与 Vulkan 契约测试由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## ADDED Requirements

### Requirement: 共享契约矩阵

测试套件 SHALL 以同一组 case 运行 Fake 与 Vulkan，覆盖 Phase 2 已公开的有效和错误路径。

#### Scenario: 公共错误一致

- **WHEN** 两个 fixture 分别为同一无效 TextureDesc 与无效 binding 布局创建资源
- **THEN** 都返回相同 ErrorCode 和无副作用的结果

### Requirement: 环境与能力区分

Vulkan 路径 MUST 区分可选功能缺失与环境/行为失败，并在 Validation error 时失败。

#### Scenario: 能力或验证环境缺失

- **WHEN** 设备不支持时间戳，或 Windows GPU 验收环境缺少 Validation Layer
- **THEN** 时间戳子用例标出因能力跳过；Validation Layer 缺失时验收返回失败

### Requirement: 阶段验证入口

Phase 2 最终验证 SHALL 提供 Debug/Release、CPU/GPU conformance、旧 Sandbox 与安装消费者的可复现证据。

#### Scenario: 隔离安装消费者

- **WHEN** 在安装目录之外用 find_package 构建消费者并运行 Windows 发布包验收
- **THEN** SDK 公共边界检查和消费者通过，Debug GPU Validation error 为零，Release 发布包可运行
