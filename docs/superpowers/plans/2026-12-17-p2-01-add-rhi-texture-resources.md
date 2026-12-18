# P2.C01 纹理与图像视图 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-01-add-rhi-texture-resources/proposal.md)约定的纹理与图像视图。

**Architecture** 保留交换链的 ColorFormat；新增 TextureFormat 与共用的颜色/深度映射。普通纹理拥有图像，视图持有内部纹理引用，销毁顺序为 view、image、memory。先使用 Vulkan device-local 独立分配，C07 替换分配策略。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/Texture.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Core/Backends/Vulkan/Private/VulkanTexture.h`
- `Core/Backends/Vulkan/Private/VulkanTexture.cpp`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Tests/RHI/TextureResourcesTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/TextureResourcesTests.cpp` 写入用例 1「越界或不一致的维度」。测试输入为创建六面 cube 时传入 5 层，或者 mip 数超过尺寸允许的最大值，断言返回 InvalidArgument，Fake 与 Vulkan 不分配对象。
- [ ] 在 `Tests/RHI/TextureResourcesTests.cpp` 写入用例 2「子资源范围错误」。测试输入为四层纹理的视图从第 3 层起覆盖 2 层，或对 D32Float 选择 color aspect，断言返回 OutOfRange 或 InvalidArgument，保持纹理有效。
- [ ] 在 `Tests/RHI/TextureResourcesTests.cpp` 写入用例 3「视图有效期」。测试输入为先释放纹理 wrapper 再释放视图，或注入绑定显存失败，断言视图保持其图像有效，最终依序销毁；失败路径回收已经分配的图像与内存。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_texture_resources`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_texture_resources`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 纹理描述符

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/Texture.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] 以 max(width,height,depth) 的位宽限制 mip；2D 深度为 1，3D 仅一层，cube 正方形且六层；RGBA8 UNORM/SRGB、BGRA8 UNORM/SRGB、D32Float 支持由 backend 按 usage 查询。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_texture_resources` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"`。检查本项返回 InvalidArgument，Fake 与 Vulkan 不分配对象。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 图像视图描述符

对应 OpenSpec 1.2。涉及 `Core/RHI/Public/Sparrow/RHI/Texture.h`、`Tests/Fakes/RHI/FakeDevice.cpp`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 新增 ITextureView；用 base < total 与 count <= total - base 校验范围，size 为零拒绝；跨设备返回 InvalidHandle。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_texture_resources` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"`。检查本项返回 OutOfRange 或 InvalidArgument，保持纹理有效。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 创建和回收

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanTexture.h`、`Core/Backends/Vulkan/Private/VulkanTexture.cpp`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`。

- [ ] 使用共享后端图像记录；VkImage 创建后选择 device-local memory type，allocate/bind 任一步失败就按逆序回收，Vulkan 失败通过 Result 返回。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_texture_resources` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"`。检查本项视图保持其图像有效，最终依序销毁；失败路径回收已经分配的图像与内存。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-01-add-rhi-texture-resources --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
