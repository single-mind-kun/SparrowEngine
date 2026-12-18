# P2.C08 批量资源上传 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-08-add-resource-upload-queue/proposal.md)约定的批量资源上传。

**Architecture** 上传队列复用 graphics queue，以 fence ticket 跟踪批次；本 change 使用后端私有 copy/layout 录制，C09 用统一 barrier 模型替换。初始纹理只上传单 mip 单 layer 的无压缩区域，staging 字节和目标引用保留至完成。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/UploadQueue.h`
- `Core/RHI/Public/Sparrow/RHI/Device.h`
- `Tests/Fakes/RHI/FakeDevice.cpp`
- `Core/Backends/Vulkan/Private/VulkanUploadQueue.cpp`
- `Core/Backends/Vulkan/Private/VulkanCommandApi.h`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Core/Backends/Vulkan/Private/VulkanQueue.cpp`
- `Tests/Fakes/RHI/FakeRhiObjects.h`
- `Tests/RHI/ResourceUploadTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/ResourceUploadTests.cpp` 写入用例 1「无效行跨度」。测试输入为宽 8 的 RGBA8 纹理提交 24 字节 row pitch，断言返回 InvalidArgument，未追加请求。
- [ ] 在 `Tests/RHI/ResourceUploadTests.cpp` 写入用例 2「批量上传」。测试输入为通过一次 Submit 写入两个不相交的缓冲区区域，断言Fake 记录一次 submit，目标范围收到原始数据，ticket 在 fence 信号后可回收。
- [ ] 在 `Tests/RHI/ResourceUploadTests.cpp` 写入用例 3「提交失败后重试」。测试输入为第一次提交故障，第二次提交成功，随后连续 Poll，断言失败时批次仍可重试且未发布 ticket；成功后仅释放一次 staging。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_resource_upload`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_upload`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 上传批次与范围

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/UploadQueue.h`、`Core/RHI/Public/Sparrow/RHI/Device.h`、`Tests/Fakes/RHI/FakeDevice.cpp`。

- [ ] 加入 EnqueueBuffer、EnqueueTexture、Submit、Poll 接口；校验 CopyDst 与设备归属；使用减法界限和检查过的乘法；如 Vulkan buffer copy 有对齐约束，由 RHI 明确拒绝非法参数。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_upload` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"`。检查本项返回 InvalidArgument，未追加请求。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 Staging 与批量提交

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanUploadQueue.cpp`、`Core/Backends/Vulkan/Private/VulkanCommandApi.h`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`。

- [ ] 按 alignment 拼接 staging 切片并统一 flush，录制 buffer/texture copy；纹理首次上传由 Undefined 到 TransferDst，再到明确的最终用途。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_upload` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"`。检查本项Fake 记录一次 submit，目标范围收到原始数据，ticket 在 fence 信号后可回收。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 上传失败恢复

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanUploadQueue.cpp`、`Core/Backends/Vulkan/Private/VulkanQueue.cpp`、`Tests/Fakes/RHI/FakeRhiObjects.h`。

- [ ] 先创建所有临时对象再提交；仅在 Submit 成功后从 pending 移到 in-flight；销毁前等待 in-flight，fence 完成后才清理 staging 与目标引用。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_resource_upload` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"`。检查本项失败时批次仍可重试且未发布 ticket；成功后仅释放一次 staging。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-08-add-resource-upload-queue --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
