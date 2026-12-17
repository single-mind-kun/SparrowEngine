# P2.C14 GPU 调试标记 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/p2-14-add-rhi-debug-markers/proposal.md)约定的GPU 调试标记。

**Architecture** RHI 暴露命令标签与类型化 debug name。Vulkan 复用当前 debug-utils 扩展的启用结果并按实际加载的函数选择启用；Fake 记录标签顺序以验证平衡。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/CommandList.h`
- `Core/RHI/Public/Sparrow/RHI/DebugMarker.h`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Core/Backends/Vulkan/Private/VulkanDiagnostics.cpp`
- `Core/Backends/Vulkan/Private/VulkanInstance.cpp`
- `Core/Backends/Vulkan/Private/VulkanCommandList.cpp`
- `Core/Backends/Vulkan/Private/VulkanDiagnostics.h`
- `Tests/RHI/DebugMarkersTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/DebugMarkersTests.cpp` 写入用例 1「标签嵌套错误」。测试输入为未 push 就 pop，或仍有打开的 label 时 End，断言返回 InvalidState；调用方可补齐后 End。
- [ ] 在 `Tests/RHI/DebugMarkersTests.cpp` 写入用例 2「命名外部设备对象」。测试输入为给另一设备的 Buffer 设置名称，断言返回 InvalidHandle，未调用后端 API。
- [ ] 在 `Tests/RHI/DebugMarkersTests.cpp` 写入用例 3「扩展关闭」。测试输入为创建设备时不启用调试扩展后录制标签并绘制，断言绘制成功，Vulkan debug-utils 调用数为零。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_debug_markers`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_debug_markers`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 命令标签

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Core/RHI/Public/Sparrow/RHI/DebugMarker.h`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 跟踪 labelDepth；Reset 清零；限制空标签或嵌入 NUL；真实 Vulkan 录制 begin/end/insert label。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_debug_markers` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"`。检查本项返回 InvalidState；调用方可补齐后 End。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 对象名称

对应 OpenSpec 1.2。涉及 `Core/RHI/Public/Sparrow/RHI/Device.h`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`、`Core/Backends/Vulkan/Private/VulkanDiagnostics.cpp`。

- [ ] 以 RHI 类型化 overload 做 owner 检查，Vulkan 私有层设置对象类型和原生句柄；无扩展时保持同样输入校验。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_debug_markers` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"`。检查本项返回 InvalidHandle，未调用后端 API。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 可选扩展回退

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanInstance.cpp`、`Core/Backends/Vulkan/Private/VulkanCommandList.cpp`、`Core/Backends/Vulkan/Private/VulkanDiagnostics.h`。

- [ ] 依据加载的函数指针启用相应操作；Fake 记录是否发出后端调用，marker 的合法性不因 build 配置而异。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_debug_markers` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"`。检查本项绘制成功，Vulkan debug-utils 调用数为零。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-14-add-rhi-debug-markers --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
