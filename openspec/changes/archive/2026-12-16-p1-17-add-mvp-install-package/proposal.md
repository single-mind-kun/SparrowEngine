# Proposal

## Why

仅能从构建树运行的应用不能证明资源路径和运行时依赖完整。Phase 1 需要一个可安装、可打包并从独立目录启动的交付物，完成 MVP 的最终部署闭环。

## What Changes

- 为第一方库、Sandbox 和公共头文件添加 install 规则。
- 安装编译后的 Shader、运行时资源和第三方许可证。
- 定义 Debug/Release 安装目录布局和运行时资源查找规则。
- 使用 CPack 生成 Windows ZIP 包。
- 解压到独立目录并运行固定帧数 smoke test。

## Capabilities

### New Capabilities

- `mvp-install-package`: 定义 Phase 1 运行时、公共开发文件、资源和 ZIP 包的安装布局及独立启动行为。

### Modified Capabilities

无。

## Impact

- 修改各 target 的 install/export 规则和 Sandbox 资源定位。
- 不发布稳定 ABI 或公共 SDK 兼容承诺；MVP 包用于验证交付闭环。
- 完成本 change 后 Phase 1 才可进入整体完成评审。
