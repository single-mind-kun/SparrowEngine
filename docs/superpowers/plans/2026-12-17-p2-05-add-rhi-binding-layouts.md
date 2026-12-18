# P2.C05 绑定布局 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-05-add-rhi-binding-layouts/proposal.md)约定的绑定布局。

**Architecture** 在 RHI 定义每个 set 的不可变 IBindingLayout，pipeline 描述持有有序布局引用。将 binding 按编号规范化，保留 MVP 空布局。固定 descriptor count 与 stage mask，descriptor indexing 留到后续需求。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/BindingLayout.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Core/Backends/Vulkan/Private/VulkanBindingLayout.cpp`
- `Core/Backends/Vulkan/Private/VulkanPipeline.cpp`
- `Tests/RHI/BindingLayoutsTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/BindingLayoutsTests.cpp` 写入用例 1「重复槽或非法 dynamic」。测试输入为同一 set 重复 binding 3，或将 dynamic 设置在 sampler 上，断言返回 InvalidArgument。
- [ ] 在 `Tests/RHI/BindingLayoutsTests.cpp` 写入用例 2「输入顺序不同」。测试输入为创建槽 {5,1} 和 {1,5} 的同内容布局，断言得到相同结构签名，dynamic slot 访问顺序为 1、5。
- [ ] 在 `Tests/RHI/BindingLayoutsTests.cpp` 写入用例 3「空与非空布局」。测试输入为分别创建 MVP 空布局 pipeline 和含一个常量槽的 pipeline，断言两种 pipeline 均可创建，外部布局 wrapper 释放后 pipeline 仍有效。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_binding_layouts`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_binding_layouts`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 绑定槽描述

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/BindingLayout.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] 支持 sampled/storage image、sampler、constant/storage buffer；count 大于零；只接受 vertex/fragment bit；dynamic 仅 buffer。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_binding_layouts` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"`。检查本项返回 InvalidArgument。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 布局顺序和兼容性

对应 OpenSpec 1.2。涉及 `Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`、`Core/RHI/Public/Sparrow/RHI/BindingLayout.h`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 用排序后的完整 slot tuple 比较签名；禁止同 set 的重复 binding；拒绝外部设备 layout。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_binding_layouts` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"`。检查本项得到相同结构签名，dynamic slot 访问顺序为 1、5。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 管线布局创建

对应 OpenSpec 1.3。涉及 `Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`、`Core/Backends/Vulkan/Private/VulkanBindingLayout.cpp`、`Core/Backends/Vulkan/Private/VulkanPipeline.cpp`。

- [ ] 扩展 VulkanPipelineApi 捕获 set 顺序和对齐的 push constant 范围；检查 stage 重复与 maxPushConstantsSize，失败回滚已创建的对象。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_binding_layouts` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"`。检查本项两种 pipeline 均可创建，外部布局 wrapper 释放后 pipeline 仍有效。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-05-add-rhi-binding-layouts --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
