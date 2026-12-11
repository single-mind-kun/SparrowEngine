# Tasks

## 1. 项目级构建入口

- [ ] 1.1 重构根 `CMakeLists.txt`，加入 `BUILD_TESTING`、`SPARROW_BUILD_SAMPLES`、`SPARROW_BUILD_EDITOR`、现代输出目录和按选项编排的子目录，并通过一次无源码树写入的 CMake configure 验证配置成功
- [x] 1.2 新增版本化 `CMakePresets.json`，定义 `windows-msvc` configure preset 以及 Debug/Release build 和 test presets，并通过 `cmake --list-presets` 验证所有约定名称可见

## 2. 第一方 Target 依赖

- [x] 2.1 将 Platform 的公共/私有 include、平台编译定义、GLFW、spdlog 和 `Vulkan::Vulkan` 迁移到 `sparrow_platform` usage requirements，新增 `sparrow::platform` alias，并通过单独构建 `sparrow_platform` 验证不依赖根全局 include 或定义
- [x] 2.2 将 Core 的公共 include 和真实链接关系迁移到 `sparrow_core`，新增 `sparrow::core` alias，并通过单独构建 `sparrow_core` 验证其依赖闭包完整
- [ ] 2.3 更新 Sandbox 使其显式链接实际使用的 alias target，删除根级全局 include 和 definition 后通过 Debug 构建验证现有 Sample 仍可编译链接

## 3. 可选组件与测试基础

- [ ] 3.1 按 `SPARROW_BUILD_SAMPLES`、`SPARROW_BUILD_EDITOR` 和 `BUILD_TESTING` 控制对应子目录，分别使用关闭配置生成构建树并检查被关闭组件的 target 或测试未被注册
- [ ] 3.2 新增 `Tests` CMake 入口和不创建窗口或 Vulkan 设备的 build-system smoke test，链接 `sparrow::core` 与 `sparrow::platform`，并通过 Debug test preset 验证 CTest 能发现且运行该测试

## 4. 集成验证

- [ ] 4.1 使用标准 presets 完成 Windows x64 Debug 和 Release 构建及测试，确认产物分别位于 `bin/<Config>`、`lib/<Config>`，并确认缺失必需依赖时配置路径由 `find_package(... REQUIRED)` 提供明确诊断

## Workflow follow-up

- 在规划审核通过后，使用 Superpowers Writing Plans 将每个任务拆成文件级测试先行步骤。
- 实现完成后运行 OpenSpec Verify，确认规范、设计、任务和构建证据一致。
- 验证通过后同步 `engine-build-system` 主规范并归档本 change。
