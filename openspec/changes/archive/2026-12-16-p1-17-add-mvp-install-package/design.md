# Design

## Context

MVP 已能从构建树运行并通过验证。最后需要 install/CPack 和相对资源定位，证明产物离开源码/构建目录仍完整。

## Goals / Non-Goals

**Goals:** 可配置 install prefix；标准目录；Shader/资源/许可证；CPack ZIP；解压 smoke。

**Non-Goals:** 不发布稳定二进制 SDK、不生成在线安装器、不处理签名、自动更新或系统级注册。

## Decisions

1. 使用 GNUInstallDirs：runtime 到 `bin`，库到 `lib`，公共头到 `include/Sparrow`，资源到 `assets`，许可证到 `licenses`。
2. Sandbox 默认以可执行文件目录为基准查找 `../assets`，允许命令行 `--asset-root` 覆盖；不编译源码绝对路径。
3. 安装导出 `SparrowEngineTargets` 仅证明结构完整，不承诺 Phase 1 ABI 稳定。
4. CPack Generator 使用 ZIP，包名包含项目版本、Windows 和 x64；Release 为正式 MVP 包配置。
5. Package smoke 解压到新临时目录，验证必需文件并运行 `--frames 300`，不会从仓库复制缺失资源补救。

## Risks / Trade-offs

- **[Risk] Vulkan loader/运行库依赖机器环境** → 包记录 Vulkan runtime 前置，不非法重分发系统组件。
- **[Risk] DLL 搜索路径** → 运行时 DLL 与 Sandbox 同目录，测试从任意工作目录启动。
- **[Trade-off] 同时安装静态库和头** → 用于结构验证，不代表正式 SDK 承诺。

## Migration Plan

添加 target install/export；安装 Shader/资源/许可证；实现相对资源根；配置 CPack；从空目录安装/打包/解压并执行 GPU smoke。
