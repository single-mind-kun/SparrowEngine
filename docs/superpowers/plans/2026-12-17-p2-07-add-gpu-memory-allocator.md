# P2.C07 GPU 内存分配 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/archive/2026-12-18-p2-07-add-gpu-memory-allocator/proposal.md)约定的GPU 内存分配。

**Architecture** 在 Vulkan backend 私有集成固定版本 VMA，静态编入一次并随包携带许可证。共享 device allocation context 保护销毁次序。Fake 通过注入失败验证契约，RHI 保留明确的访问模式。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/Buffer.h`
- `Core/Backends/Vulkan/Private/VulkanAllocator.cpp`
- `Core/Backends/Vulkan/CMakeLists.txt`
- `Resource/Licenses/THIRD-PARTY-NOTICES.md`
- `Core/Backends/Vulkan/Private/VulkanBuffer.cpp`
- `Core/Backends/Vulkan/Private/VulkanAllocator.h`
- `Core/Backends/Vulkan/Private/VulkanTexture.cpp`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Tests/Fakes/Vulkan/FakeVulkanBufferApi.h`
- `Tests/RHI/GpuMemoryAllocatorTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/GpuMemoryAllocatorTests.cpp` 写入用例 1「GPU-only 访问」。测试输入为创建 GPU-only Buffer 后调用现有 Upload，断言创建成功，Upload 返回 Unsupported；原有 CpuToGpu Buffer 正常上传。
- [ ] 在 `Tests/RHI/GpuMemoryAllocatorTests.cpp` 写入用例 2「写入非 coherent 内存」。测试输入为对 host-visible 非 coherent buffer 写入非零 offset 的段，断言Flush 覆盖整段写入，失败返回结构化错误，映射在两条路径上均释放。
- [ ] 在 `Tests/RHI/GpuMemoryAllocatorTests.cpp` 写入用例 3「注入分配失败」。测试输入为分配器返回显存不足，然后正常关闭设备，断言调用方收到 BackendFailure，资源计数归零，allocator 的销毁早于 device。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_gpu_memory_allocator`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_gpu_memory_allocator`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 分配策略

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/Buffer.h`、`Core/Backends/Vulkan/Private/VulkanAllocator.cpp`、`Core/Backends/Vulkan/CMakeLists.txt`、`Resource/Licenses/THIRD-PARTY-NOTICES.md`。

- [ ] 采用 VMA AUTO 策略配合 host access flag；添加 MemoryAccess::GpuOnly，CPU 写走现有 Upload 入口；VMA 仅 Vulkan backend 可见。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_gpu_memory_allocator` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"`。检查本项创建成功，Upload 返回 Unsupported；原有 CpuToGpu Buffer 正常上传。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 映射与 Flush

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanBuffer.cpp`、`Core/Backends/Vulkan/Private/VulkanAllocator.h`、`Core/Backends/Vulkan/Private/VulkanAllocator.cpp`。

- [ ] map、copy、vmaFlushAllocation、unmap，保持旧越界语义，mock 捕获 offset/size，使用 VMA 处理 atom 对齐。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_gpu_memory_allocator` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"`。检查本项Flush 覆盖整段写入，失败返回结构化错误，映射在两条路径上均释放。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 分配失败与销毁

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanTexture.cpp`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`、`Tests/Fakes/Vulkan/FakeVulkanBufferApi.h`。

- [ ] 以 backend 私有 allocator facade 提供测试接缝；保留设备拥有对象的契约，停止接受提交后 drain 资源，并按 allocation→allocator→device 顺序收尾。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_gpu_memory_allocator` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"`。检查本项调用方收到 BackendFailure，资源计数归零，allocator 的销毁早于 device。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-07-add-gpu-memory-allocator --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
