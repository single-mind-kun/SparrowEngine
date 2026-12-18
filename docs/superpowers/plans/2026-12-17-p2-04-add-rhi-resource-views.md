# P2.C04 资源视图 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-04-add-rhi-resource-views/proposal.md)约定的资源视图。

**Architecture** 纹理视图复用 C01 的 ITextureView。新增 IResourceView 区分视图类型，构造时校验并保留后端资源记录；常量和存储的设备 alignment 由后端读取。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/ResourceView.h`
- `Core/RHI/Public/Sparrow/RHI/Texture.h`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Core/RHI/Public/Sparrow/RHI/Buffer.h`
- `Core/Backends/Vulkan/Private/VulkanBuffer.cpp`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Core/Backends/Vulkan/Private/VulkanResourceView.h`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Tests/RHI/ResourceViewsTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/ResourceViewsTests.cpp` 写入用例 1「非法 Storage 格式」。测试输入为使用 RGBA8 sRGB 或 D32Float 请求 Storage Texture View，断言返回 Unsupported 且不写入任何绑定。
- [ ] 在 `Tests/RHI/ResourceViewsTests.cpp` 写入用例 2「超出缓冲区」。测试输入为对 256 字节 Buffer 创建 offset=240、size=32 的视图，断言返回 OutOfRange，Buffer 保持可使用。
- [ ] 在 `Tests/RHI/ResourceViewsTests.cpp` 写入用例 3「释放 Buffer 后继续持有视图」。测试输入为应用释放 Buffer 的 wrapper，再释放一个有效 Constant View，断言记录的资源到视图释放才销毁；外部设备拒绝使用该视图。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_resource_views`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_views`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 Sampled 和 Storage Texture View

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/ResourceView.h`、`Core/RHI/Public/Sparrow/RHI/Texture.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] 定义 SampledTexture 与 StorageTexture 类型；存储视图单 mip；使用设备的 per-format 检查，显式排除首版的 sRGB/depth storage。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_views` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"`。检查本项返回 Unsupported 且不写入任何绑定。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 Constant 和 Storage Buffer View

对应 OpenSpec 1.2。涉及 `Core/RHI/Public/Sparrow/RHI/Buffer.h`、`Core/RHI/Public/Sparrow/RHI/ResourceView.h`、`Core/Backends/Vulkan/Private/VulkanBuffer.cpp`。

- [ ] 追加 BufferUsage::Constant/Storage 并映射 uniform/storage bits；用 size <= bufferSize - offset 防整数回绕；校验两种 descriptor 各自 offset alignment 和 max range。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_views` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"`。检查本项返回 OutOfRange，Buffer 保持可使用。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 视图所有权

对应 OpenSpec 1.3。涉及 `Core/RHI/Public/Sparrow/RHI/Device.h`、`Core/Backends/Vulkan/Private/VulkanResourceView.h`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 在 Buffer wrapper 与 ResourceView 间共享内部 allocation 记录；ResourceView 与 texture view 共享视图记录；Vulkan descriptor 写入仍在 C06。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_views` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"`。检查本项记录的资源到视图释放才销毁；外部设备拒绝使用该视图。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-04-add-rhi-resource-views --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
