# P2.C12 Shader 反射 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/p2-12-add-shader-reflection/proposal.md)约定的Shader 反射。

**Architecture** 在 Vulkan SPIR-V 实现私有集成固定版本反射库，通过 RHI 返回只读元数据。应用仍声明 vertex binding/stride 和 pipeline layout，反射用于对照而非推导物理布局。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/ShaderReflection.h`
- `Core/RHI/Public/Sparrow/RHI/ShaderModule.h`
- `Core/Backends/Vulkan/Private/VulkanShaderModule.cpp`
- `Core/Backends/Vulkan/Private/VulkanShaderReflection.cpp`
- `Core/Backends/Vulkan/CMakeLists.txt`
- `Resource/Licenses/THIRD-PARTY-NOTICES.md`
- `Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`
- `Core/Backends/Vulkan/Private/VulkanPipeline.cpp`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Tests/RHI/ShaderReflectionTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/ShaderReflectionTests.cpp` 写入用例 1「确定性反射」。测试输入为反射带两个 descriptor set、location 0/2 与一个 push constant block 的 vertex shader，断言返回按 set/binding、location 排序的数据及精确的 offset/size。
- [ ] 在 `Tests/RHI/ShaderReflectionTests.cpp` 写入用例 2「非法输入」。测试输入为提交截断模块、缺失入口点或 runtime descriptor array，断言分别返回 InvalidShaderCode、NotFound 或 Unsupported，不产生部分 metadata。
- [ ] 在 `Tests/RHI/ShaderReflectionTests.cpp` 写入用例 3「布局冲突」。测试输入为vertex shader 在 set 0 binding 2 使用 constant buffer，但 layout 声明 sampler，断言返回 InvalidPipelineDescription，错误包含 set、binding 或 location。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_shader_reflection`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_shader_reflection`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 入口点反射

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/ShaderReflection.h`、`Core/RHI/Public/Sparrow/RHI/ShaderModule.h`、`Core/Backends/Vulkan/Private/VulkanShaderModule.cpp`。

- [ ] metadata 深拷贝反射结果；忽略 builtin 输入；记录 stage、count、kind 和 size；对 entry point 缓存只读结果。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_shader_reflection` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"`。检查本项返回按 set/binding、location 排序的数据及精确的 offset/size。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 不支持与错误诊断

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanShaderReflection.cpp`、`Core/Backends/Vulkan/CMakeLists.txt`、`Resource/Licenses/THIRD-PARTY-NOTICES.md`。

- [ ] 固定依赖版本、许可和离线构建；在调用解析库前做字、magic 与长度检查；测试 shader 通过既有 CMake shader helper 编译。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_shader_reflection` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"`。检查本项分别返回 InvalidShaderCode、NotFound 或 Unsupported，不产生部分 metadata。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 管线声明一致性

对应 OpenSpec 1.3。涉及 `Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`、`Core/Backends/Vulkan/Private/VulkanPipeline.cpp`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 用同一 RHI 校验函数比较 stage visibility、kind、count、location/format 和 push constant range 覆盖；Fake 注入 metadata 模拟一致性；不把反射 location 当成应用 buffer offset。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_shader_reflection` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"`。检查本项返回 InvalidPipelineDescription，错误包含 set、binding 或 location。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-12-add-shader-reflection --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
