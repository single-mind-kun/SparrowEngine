# Proposal

## Why

当前构建脚本依赖全局包含目录、全局编译定义和隐式依赖传播，无法可靠表达渲染引擎各模块的边界。后续 RHI、资源、工具链和多后端开发需要先建立可复现、可测试、可按 target 扩展的构建基础。

## What Changes

- 将现有第一方模块纳入显式的 CMake target 依赖关系，停止新增全局包含目录和全局编译定义。
- 建立统一的项目构建选项，用于控制测试、示例和编辑器。
- 增加 CMake Presets，提供 Windows x64 Debug 和 Release 的标准配置入口。
- 接入 CTest 基础设施，使后续 change 可以按模块注册测试。
- 统一第一方 target 的命名、输出目录和 alias 规则。
- 保持现有运行时功能范围不变；本 change 不重构 Vulkan 对象，不创建 RHI，也不实现新的渲染行为。

## Capabilities

### New Capabilities

- `engine-build-system`: 定义引擎模块如何通过标准 Preset 配置、通过显式 target 依赖构建，并向后续测试和工具模块提供稳定构建入口。

### Modified Capabilities

无。

## Impact

- 影响根 `CMakeLists.txt`、现有 Platform/Core/Editor/Sample 构建脚本以及新增的 CMake Presets 和测试入口。
- 不改变现有 C++ 公共 API 和 Vulkan 运行时行为。
- 后续所有模块化 change 将依赖本 change 形成的 target 级构建约束。
