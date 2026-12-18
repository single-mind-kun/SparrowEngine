# P2.C09 资源状态与屏障 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-09-add-rhi-resource-barriers/proposal.md)约定的资源状态与屏障。

**Architecture** 按 graphics queue 的提交顺序维护资源状态。CommandList 保存局部状态差分，Submit 校验起始状态，直到原生提交成功才合并。使用 Vulkan 同步 2 映射，作为 Phase 2 的 Vulkan 适配条件。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/ResourceBarrier.h`
- `Core/RHI/Public/Sparrow/RHI/CommandList.h`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Core/Backends/Vulkan/Private/VulkanCommandList.cpp`
- `Core/Backends/Vulkan/Private/VulkanQueue.cpp`
- `Core/Backends/Vulkan/Private/VulkanSwapchain.cpp`
- `Core/Backends/Vulkan/Private/VulkanUploadQueue.cpp`
- `Core/Renderer/Private/Passes/TrianglePass.cpp`
- `Tests/Backends/Vulkan/OffscreenRenderSmoke.cpp`
- `Tests/RHI/ResourceBarriersTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/ResourceBarriersTests.cpp` 写入用例 1「子资源独立」。测试输入为把 mip 1 从 CopyDst 转 ShaderRead 并读取 mip 0 的跟踪状态，断言只改变 mip 1；错误 before 或越界范围返回错误且整批无副作用。
- [ ] 在 `Tests/RHI/ResourceBarriersTests.cpp` 写入用例 2「录制后提交失败」。测试输入为提交一条含 transition 的命令列表时注入失败，再按原状态重试，断言全局状态保持原值，重试成功后发布新状态。
- [ ] 在 `Tests/RHI/ResourceBarriersTests.cpp` 写入用例 3「交换图像首次使用与再次使用」。测试输入为第一次和再次 Acquire 同一张交换图像，分别录制 attachment 和 present 转换，断言首次从 Undefined、再次从 Present 开始，resize 后新图像重新初始化，无 Validation error。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_resource_barriers`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_barriers`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 显式状态转换

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/ResourceBarrier.h`、`Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 状态覆盖 Undefined、CopySrc/Dst、VertexRead、ConstantRead、ShaderRead、StorageReadWrite、ColorAttachment、DepthAttachment、Present。Buffer 首版整资源跟踪，Texture 以 mip/layer 为键；使用合法资源 usage 检查。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_barriers` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"`。检查本项只改变 mip 1；错误 before 或越界范围返回错误且整批无副作用。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 提交状态事务

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanCommandList.cpp`、`Core/Backends/Vulkan/Private/VulkanQueue.cpp`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 在队列锁内按列表顺序模拟合并，拒绝过期的首个 before，再 submit，成功才提交 delta；把访问 mask、stage 和 layout 封装在私有映射。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_barriers` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"`。检查本项全局状态保持原值，重试成功后发布新状态。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 呈现与上传迁移

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanSwapchain.cpp`、`Core/Backends/Vulkan/Private/VulkanUploadQueue.cpp`、`Core/Renderer/Private/Passes/TrianglePass.cpp`、`Tests/Backends/Vulkan/OffscreenRenderSmoke.cpp`。

- [ ] 新增交换图像的 typed 借用引用，旧 TransitionColorAttachment 转译到相同状态跟踪；C08 上传和 C03 离屏 fixture 改用公开 barrier，同状态写转写仍需要相应访问依赖。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_barriers` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"`。检查本项首次从 Undefined、再次从 Present 开始，resize 后新图像重新初始化，无 Validation error。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-09-add-rhi-resource-barriers --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
