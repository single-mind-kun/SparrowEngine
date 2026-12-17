# P2.C13 设备能力查询 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/p2-13-add-rhi-capability-query/proposal.md)约定的设备能力查询。

**Architecture** 沿用 AdapterInfo 的基本筛选结果，新增逻辑设备快照查询。Vulkan 返回实际启用的功能、限制及针对纹理描述的格式用量支持；早期 C01/C02/C04 内部检查复用同一数据源。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/Capabilities.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Core/Backends/Vulkan/Private/VulkanDeviceApi.h`
- `Core/Backends/Vulkan/Private/PhysicalDeviceInfo.h`
- `Core/Backends/Vulkan/Private/VulkanTexture.cpp`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Tests/Fakes/RHI/FakeDevice.h`
- `Tests/RHI/CapabilitiesTests.cpp`
- `Tests/RHI/CapabilityQueryTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/CapabilityQueryTests.cpp` 写入用例 1「已报告但未启用的特性」。测试输入为物理设备支持可选特性但创建设备时未启用，断言Adapter 可以报告候选，逻辑设备查询给出 false。
- [ ] 在 `Tests/RHI/CapabilityQueryTests.cpp` 写入用例 2「同格式区分用途」。测试输入为查询 RGBA8 sRGB 的 sampled 与 storage，断言在支持采样的设备上 sampled 返回可用，storage 返回不可用；未知格式返回 Unsupported。
- [ ] 在 `Tests/RHI/CapabilityQueryTests.cpp` 写入用例 3「设备限制变化」。测试输入为用 Fake 设备注入不同最大纹理尺寸与常量对齐，查询后尝试越界描述符，断言两个校验入口都应用注入限制；查询过程中不创建 GPU 对象。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_capability_query`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_capability_query`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 能力和限制

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/Capabilities.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`。

- [ ] 增加 maxTextureDimension、buffer offset/range、maxAnisotropy、graphics timestamp valid bits 与 period；快照与 Vulkan 创建时的 enabled 数据一致。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_capability_query` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"`。检查本项Adapter 可以报告候选，逻辑设备查询给出 false。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 格式能力

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanDeviceApi.h`、`Core/Backends/Vulkan/Private/PhysicalDeviceInfo.h`、`Core/Backends/Vulkan/Private/VulkanTexture.cpp`。

- [ ] 用 format properties 加 image format query 校验 format/usage/dimension 的组合，Fake 返回可注入的确定性矩阵。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_capability_query` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"`。检查本项在支持采样的设备上 sampled 返回可用，storage 返回不可用；未知格式返回 Unsupported。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 查询与创建一致

对应 OpenSpec 1.3。涉及 `Tests/Fakes/RHI/FakeDevice.cpp`、`Tests/Fakes/RHI/FakeDevice.h`、`Tests/RHI/CapabilitiesTests.cpp`。

- [ ] 集中从设备快照读取 limits；将 C01/C02/C04 的 Vulkan 局部查询委托到同一校验路径。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_capability_query` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"`。检查本项两个校验入口都应用注入限制；查询过程中不创建 GPU 对象。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-13-add-rhi-capability-query --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
