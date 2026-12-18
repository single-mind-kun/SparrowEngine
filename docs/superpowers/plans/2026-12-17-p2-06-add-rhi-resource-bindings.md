# P2.C06 资源绑定 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-06-add-rhi-resource-bindings/proposal.md)约定的资源绑定。

**Architecture** 使用完整写入创建不可变 IResourceBindingSet。单次创建校验整批，私有 descriptor pools 按类型容量分配，以共享记录保护 set 及其资源直至 command 完成。旧空布局 draw 继续工作。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/ResourceBinding.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Core/RHI/Public/Sparrow/RHI/CommandList.h`
- `Core/Backends/Vulkan/Private/VulkanCommandList.cpp`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Core/Backends/Vulkan/Private/VulkanResourceBinding.cpp`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Tests/Backends/Vulkan/DescriptorDrawSmoke.cpp`
- `Tests/RHI/ResourceBindingsTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/ResourceBindingsTests.cpp` 写入用例 1「缺少数组项或混入外部设备」。测试输入为数组声明 2 项仅写入一项，或任一 sampler 来自另一设备，断言返回 InvalidArgument 或 InvalidHandle，原生 descriptor 更新次数为零。
- [ ] 在 `Tests/RHI/ResourceBindingsTests.cpp` 写入用例 2「偏移不对齐」。测试输入为给一项 alignment=256 的 dynamic constant slot 传入 128，或最终范围超出 Buffer，断言返回 InvalidArgument 或 OutOfRange，保留原绑定。
- [ ] 在 `Tests/RHI/ResourceBindingsTests.cpp` 写入用例 3「Pool 用尽后再次分配」。测试输入为一个 pool 无法分配后申请下一个，并在 fence 完成前释放 set wrapper，断言新分配正常，旧 descriptor 仍可完成提交；完成并 Reset 后才返还分配。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_resource_bindings`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_bindings`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 资源集创建

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/ResourceBinding.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] 按 (binding,arrayIndex) 展开并构建完整覆盖表，校验重复项和视图类型，在成功后才分配/写入 VkDescriptorSet。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_bindings` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"`。检查本项返回 InvalidArgument 或 InvalidHandle，原生 descriptor 更新次数为零。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 绑定与动态偏移

对应 OpenSpec 1.2。涉及 `Core/RHI/Public/Sparrow/RHI/CommandList.h`、`Core/Backends/Vulkan/Private/VulkanCommandList.cpp`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 先匹配 set index 和结构签名，再检查 offset 数量、alignment 与 view 的最终范围；Draw 检查所有必需 set 已绑定。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_bindings` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"`。检查本项返回 InvalidArgument 或 OutOfRange，保留原绑定。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 Descriptor Pool 生命周期

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanResourceBinding.cpp`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`、`Core/Backends/Vulkan/Private/VulkanCommandList.cpp`、`Tests/Backends/Vulkan/DescriptorDrawSmoke.cpp`。

- [ ] 区分 out-of-pool/fragmented 与其它失败；重试只处理前两者。CommandList 保存共享引用至安全 Reset 或销毁。GPU smoke 在 C06 使用 sampler 独立写入和 dynamic constant draw。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_bindings` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"`。检查本项新分配正常，旧 descriptor 仍可完成提交；完成并 Reset 后才返还分配。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 在 `Tests/CMakeLists.txt` 将 `Tests/Backends/Vulkan/DescriptorDrawSmoke.cpp` 注册为 `vulkan.descriptor-draw-smoke`，标签使用 `integration;gpu;smoke`。用现有 shader 构建规则生成带 dynamic constant binding 的测试 SPIR-V。
- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Bindings`。确认Bindings 门禁全部通过。
- [ ] 运行 `openspec.cmd validate p2-06-add-rhi-resource-bindings --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
