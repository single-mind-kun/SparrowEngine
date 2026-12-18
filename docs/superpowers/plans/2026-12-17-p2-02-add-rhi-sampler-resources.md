# P2.C02 采样器 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-02-add-rhi-sampler-resources/proposal.md)约定的采样器。

**Architecture** Sampler 与纹理解耦。各后端共用描述符校验，Vulkan 在设备创建时选择性启用各向异性并检查限制，能力不够的适配器继续支持普通采样。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/Sampler.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Core/Backends/Vulkan/Private/VulkanDeviceApi.h`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Core/Backends/Vulkan/Private/VulkanSampler.h`
- `Core/Backends/Vulkan/Private/VulkanSampler.cpp`
- `Tests/RHI/SamplerResourcesTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/SamplerResourcesTests.cpp` 写入用例 1「LOD 无效」。测试输入为最大 LOD 小于最小 LOD，或任一 LOD 为 NaN，断言返回 InvalidArgument，未创建 sampler。
- [ ] 在 `Tests/RHI/SamplerResourcesTests.cpp` 写入用例 2「可选能力关闭」。测试输入为请求 8× 各向异性而逻辑设备未启用此特性，断言返回 Unsupported，普通采样仍可创建。
- [ ] 在 `Tests/RHI/SamplerResourcesTests.cpp` 写入用例 3「过滤和寻址独立」。测试输入为请求 min nearest、mag linear、U repeat、V clamp 后释放 sampler，断言Vulkan 参数分别映射，销毁调用发生一次。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_sampler_resources`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_sampler_resources`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 采样参数

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/Sampler.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] Filter 枚举支持 nearest/linear；AddressMode 支持 repeat、mirror、clamp-to-edge；默认 nearest/clamp-to-edge；显式校验全部枚举和有限值。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_sampler_resources` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"`。检查本项返回 InvalidArgument，未创建 sampler。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 各向异性限制

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanDeviceApi.h`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] maxAnisotropy=1 表示关闭；小于 1、非有限值或超过已启用设备限制返回 InvalidArgument。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_sampler_resources` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"`。检查本项返回 Unsupported，普通采样仍可创建。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 采样器生命周期

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanSampler.h`、`Core/Backends/Vulkan/Private/VulkanSampler.cpp`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`。

- [ ] 沿用 Device factory 和创建失败注入，记录设备身份供 C06 使用，vkCreateSampler 失败时不产生 wrapper。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_sampler_resources` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"`。检查本项Vulkan 参数分别映射，销毁调用发生一次。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-02-add-rhi-sampler-resources --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
