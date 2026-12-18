# P2.C10 多帧上下文 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-10-add-multi-frame-contexts/proposal.md)约定的多帧上下文。

**Architecture** 默认保留两帧，可配置 1–3 帧。每个 frame slot 持有 command、fence 和 acquire semaphore；render-finished semaphore 随 swapchain image 管理。利用 fence 回收 frame slot，按重新 Acquire 同一张图像的顺序复用呈现 semaphore。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/Renderer/Public/Sparrow/Renderer/Renderer.h`
- `Core/Renderer/Private/Renderer.cpp`
- `Tests/Renderer/RendererTests.cpp`
- `Core/Backends/Vulkan/Private/VulkanSwapchain.cpp`
- `Tests/Renderer/ResizeTests.cpp`
- `Tests/Backends/Vulkan/DescriptorDrawSmoke.cpp` 的上传与像素回读场景
- `Tests/RHI/MultiFrameContextsTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/MultiFrameContextsTests.cpp` 写入用例 1「三帧回绕」。测试输入为配置 3 个 slots，连续成功提交第四帧，断言第四帧先等待并回收 slot 0；其它 slot 不被提前重置。
- [ ] 在 `Tests/RHI/MultiFrameContextsTests.cpp` 写入用例 2「帧索引与交换图像不等」。测试输入为两个 frame slots 和三个 swapchain images 以 2、0、1、2 的顺序 Acquire，断言呈现信号按图像 2、0、1、2 选择；resize 后使用新集合且旧呈现已完成。
- [ ] 在 `Tests/RHI/MultiFrameContextsTests.cpp` 写入用例 3「等待超时」。测试输入为复用前 fence 等待超时后重试，断言首次不回收不重置，成功等待后只释放一次；过期 token 仍返回 InvalidFrameState。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_multi_frame_contexts`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_multi_frame_contexts`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 可配置 frame slots

对应 OpenSpec 1.1。涉及 `Core/Renderer/Public/Sparrow/Renderer/Renderer.h`、`Core/Renderer/Private/Renderer.cpp`、`Tests/Renderer/RendererTests.cpp`。

- [ ] 增加受检创建入口和 RendererConfig；默认构造路径保持两帧。使用 vector<FrameContext>；仅在准备好 Submit 后重置 fence，提交失败时禁止将未提交 fence 当作 in-flight。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_multi_frame_contexts` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"`。检查本项第四帧先等待并回收 slot 0；其它 slot 不被提前重置。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 每图像呈现同步

对应 OpenSpec 1.2。涉及 `Core/Renderer/Private/Renderer.cpp`、`Core/Backends/Vulkan/Private/VulkanSwapchain.cpp`、`Tests/Renderer/ResizeTests.cpp`。

- [ ] 区分 graphics fence 和 present queue 完成；正常 frame loop 不 WaitIdle，重建/关闭时走显式队列 drain 后销毁旧代资源。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_multi_frame_contexts` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"`。检查本项呈现信号按图像 2、0、1、2 选择；resize 后使用新集合且旧呈现已完成。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 延迟回收与失败

对应 OpenSpec 1.3。涉及 `Core/Renderer/Public/Sparrow/Renderer/Renderer.h`、`Core/Renderer/Private/Renderer.cpp`、`Tests/Renderer/RendererTests.cpp`、`Tests/Backends/Vulkan/DescriptorDrawSmoke.cpp`。

- [ ] 在 slot 挂载回收对象，用现有 FrameToken generation 检查；GPU smoke 验证带上传与 barrier 的读写路径，另运行 300 帧和 resize。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_multi_frame_contexts` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"`。检查本项首次不回收不重置，成功等待后只释放一次；过期 token 仍返回 InvalidFrameState。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 在 `Tests/CMakeLists.txt` 将 descriptor 绘制 fixture 的上传与像素回读场景注册为 `vulkan.upload-barrier-smoke`，标签使用 `integration;gpu;smoke`。通过上传 ticket、着色器读用量和可比较的输出覆盖 C07 到 C09 的连接路径。
- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Frames`。确认Frames 门禁全部通过。
- [ ] 运行 `openspec.cmd validate p2-10-add-multi-frame-contexts --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
