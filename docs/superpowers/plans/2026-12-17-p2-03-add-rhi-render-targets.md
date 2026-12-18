# P2.C03 颜色与深度附件 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-03-add-rhi-render-targets/proposal.md)约定的颜色与深度附件。

**Architecture** 在 BeginRendering 增加 typed attachment 路径，保留 Phase 1 的颜色入口。兼容性校验使用 pipeline 的附件格式签名，颜色和深度映射到 Vulkan dynamic rendering。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/RenderingCommands.h`
- `Core/RHI/Public/Sparrow/RHI/CommandList.h`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`
- `Core/Backends/Vulkan/Private/VulkanCommandList.cpp`
- `Core/Backends/Vulkan/Private/VulkanPipeline.cpp`
- `Core/Backends/Vulkan/Private/VulkanCommandApi.h`
- `Core/Renderer/Private/Passes/TrianglePass.cpp`
- `Tests/Backends/Vulkan/OffscreenRenderSmoke.cpp`
- `Tests/RHI/RenderTargetsTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/RenderTargetsTests.cpp` 写入用例 1「离屏颜色和深度清除」。测试输入为使用同尺寸单 mip 的 RGBA8 和 D32Float 视图开启渲染并清除，断言两个附件都提交正确的 clear 参数，能成功结束渲染。
- [ ] 在 `Tests/RHI/RenderTargetsTests.cpp` 写入用例 2「颜色或深度不匹配」。测试输入为用 D32Float 视图作为颜色附件，或绑定深度格式不匹配的 pipeline，断言返回 InvalidArgument 或 InvalidPipelineDescription，未记录不合法的原生命令。
- [ ] 在 `Tests/RHI/RenderTargetsTests.cpp` 写入用例 3「窗口与离屏共存」。测试输入为先运行 Sandbox 三角形，再创建离屏颜色和深度并记录清除，断言Sandbox 完成既定帧数，离屏清除无 Validation error。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_render_targets`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_render_targets`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 颜色与深度描述

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/RenderingCommands.h`、`Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 新增 RenderingDesc、ColorAttachmentDesc、DepthAttachmentDesc，首版单采样、单 layer，颜色成功场景覆盖至少一个槽。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_render_targets` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"`。检查本项两个附件都提交正确的 clear 参数，能成功结束渲染。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 附件兼容性

对应 OpenSpec 1.2。涉及 `Core/RHI/Public/Sparrow/RHI/GraphicsPipeline.h`、`Core/Backends/Vulkan/Private/VulkanCommandList.cpp`、`Core/Backends/Vulkan/Private/VulkanPipeline.cpp`。

- [ ] pipeline 描述扩展 depth format、depth test/write 和 compare op；旧 colorFormat 规范化为单颜色；验证每一个已选 mip 的尺寸覆盖 render area。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_render_targets` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"`。检查本项返回 InvalidArgument 或 InvalidPipelineDescription，未记录不合法的原生命令。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 保留现有绘制入口

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanCommandApi.h`、`Core/Backends/Vulkan/Private/VulkanCommandList.cpp`、`Core/Renderer/Private/Passes/TrianglePass.cpp`、`Tests/Backends/Vulkan/OffscreenRenderSmoke.cpp`。

- [ ] C03 GPU fixture 在 Vulkan 测试私有层准备附件布局并提交 clear；C09 用公开 barrier 替换 fixture 的原生布局准备。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_render_targets` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"`。检查本项Sandbox 完成既定帧数，离屏清除无 Validation error。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 在 `Tests/CMakeLists.txt` 将 `Tests/Backends/Vulkan/OffscreenRenderSmoke.cpp` 注册为 `vulkan.offscreen-render-smoke`，标签使用 `integration;gpu;smoke`。测试捕获 Debug Vulkan Validation error 并以失败退出。
- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Resources`。确认Resources 门禁全部通过。
- [ ] 运行 `openspec.cmd validate p2-03-add-rhi-render-targets --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
