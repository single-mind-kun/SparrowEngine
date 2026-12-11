# engine-build-system Specification

## Purpose

为 SparrowEngine 提供可复现、可组合且可验证的标准构建入口，使各引擎模块能够通过显式 CMake target 依赖独立演进。

## Requirements

### Requirement: 标准 Windows 构建入口
构建系统 SHALL 提供版本化的 CMake Presets，用于在 Windows x64 环境配置项目，并分别构建 Debug 和 Release 配置。

#### Scenario: 配置 Windows 开发构建
- **WHEN** 开发者在满足编译器和依赖要求的环境中运行版本化的 Windows configure preset
- **THEN** CMake 在项目内独立的、被版本控制忽略的构建树中生成构建系统，并成功生成 Debug 和 Release 可用的构建系统

#### Scenario: 构建 Debug 配置
- **WHEN** 开发者运行 Windows Debug build preset
- **THEN** 所有已启用的第一方 target 以 Debug 配置成功构建

#### Scenario: 构建 Release 配置
- **WHEN** 开发者运行 Windows Release build preset
- **THEN** 所有已启用的第一方 target 以 Release 配置成功构建

### Requirement: 显式 Target 依赖
每个第一方模块 MUST 通过自己的 CMake target 声明源文件、公共包含目录、私有包含目录、编译要求和链接依赖，构建不得依赖根目录注入的全局包含路径或全局链接关系。

#### Scenario: 下游 target 使用公共头文件
- **WHEN** 下游 target 链接一个第一方模块并包含该模块的公共头文件
- **THEN** CMake 仅通过该模块声明的 PUBLIC 或 INTERFACE usage requirements 提供所需编译环境

#### Scenario: 未声明依赖不会隐式可见
- **WHEN** 一个 target 未链接提供某公共头文件的模块
- **THEN** 构建系统不会通过全局包含目录使该头文件隐式可用

### Requirement: 稳定 Target 命名
构建系统 SHALL 为第一方库提供稳定的 `sparrow::` 命名空间 alias，并保留可直接构建的具体 target 名称。

#### Scenario: 应用链接引擎模块
- **WHEN** Application 或测试 target 声明引擎模块依赖
- **THEN** 它可以通过对应的 `sparrow::` alias 链接该模块

### Requirement: 可选组件配置
构建系统 SHALL 提供明确的 cache option 控制 Sample、Editor 和测试组件，并在组件关闭时不创建对应 target。

#### Scenario: 关闭 Sample
- **WHEN** 开发者在配置时关闭 Sample 选项
- **THEN** 构建树不包含 Sparrow Sandbox 可执行 target

#### Scenario: 关闭 Editor
- **WHEN** 开发者在配置时关闭 Editor 选项
- **THEN** 构建树不包含 Editor target，其他已启用模块仍可配置和构建

#### Scenario: 关闭测试
- **WHEN** 开发者在配置时关闭测试选项
- **THEN** 构建树不注册 SparrowEngine 测试且运行时模块仍可构建

### Requirement: CTest 集成
启用测试时，构建系统 MUST 通过 CTest 注册至少一个不要求窗口或 GPU 的构建系统 smoke test，并允许后续模块追加测试。

#### Scenario: 运行 CPU-only smoke test
- **WHEN** 开发者构建测试 target 并通过对应 test preset 运行 CTest
- **THEN** 构建系统 smoke test 在不创建窗口和 Vulkan 设备的情况下通过

### Requirement: 可预测的构建产物
构建系统 SHALL 按运行时、库和配置组织第一方产物，使 Debug 与 Release 产物不会互相覆盖。

#### Scenario: 同时构建两种配置
- **WHEN** 开发者在同一构建树中依次构建 Debug 和 Release
- **THEN** 两种配置的可执行文件和库位于可区分的构建目录且均保持可用

### Requirement: 缺失依赖诊断
构建系统 MUST 在必需的编译器、图形 SDK 或第三方依赖不可用时终止配置，并输出可定位缺失依赖的错误信息。

#### Scenario: Vulkan SDK 不可用
- **WHEN** 当前阶段启用的 Platform target 需要 Vulkan 而 CMake 无法找到 Vulkan SDK
- **THEN** 配置失败并明确指出 Vulkan 依赖不可用
