# mvp-install-package Specification

## Purpose

为 Phase 1 提供包含 Sandbox、引擎库、公共头、Shader、资源和许可证的可安装布局及可独立运行的 Windows ZIP 包。

## Requirements

### Requirement: 安装目录布局
安装流程 SHALL 按 `bin`、`lib`、`include`、`assets` 和 `licenses` 组织运行时与开发文件，并区分 Debug 和 Release 配置。

#### Scenario: 安装 Release
- **WHEN** 开发者安装 Release 构建到空目录
- **THEN** 目录包含 Sandbox、所需库、公共头、编译后 Shader、运行时资源和许可证

### Requirement: 独立资源定位
安装后的 Sandbox MUST 相对可执行文件或显式资源根定位资源，不依赖源码绝对路径或构建树。

#### Scenario: 从安装目录启动
- **WHEN** 源码目录不是当前工作目录且用户启动已安装 Sandbox
- **THEN** 应用找到 Shader 和资源并完成固定帧数运行

### Requirement: Windows ZIP 包
CPack SHALL 生成可解压的 Windows ZIP 包，其内容与 Release 安装布局一致。

#### Scenario: 生成 ZIP
- **WHEN** 开发者对已验证的 Release 构建运行 package preset
- **THEN** 生成一个非空 ZIP 且包含顶层 SparrowEngine 安装目录

### Requirement: 解压后 Smoke 验证
交付验证 MUST 在新的空目录解压 ZIP 并从解压内容运行固定帧数 GPU smoke test。

#### Scenario: 验证解压包
- **WHEN** ZIP 被解压到仓库和构建树之外的临时目录
- **THEN** Sandbox 在超时前以零退出码运行完成且 Validation error 为零

### Requirement: 缺失资源诊断
安装后的应用在必需 Shader 或资源缺失时 MUST 返回结构化启动错误，并输出缺失的相对资源路径。

#### Scenario: 删除必需 Shader
- **WHEN** 安装目录缺少 MVP Vertex Shader 产物
- **THEN** Sandbox 启动失败、返回非零状态并报告缺失相对路径
