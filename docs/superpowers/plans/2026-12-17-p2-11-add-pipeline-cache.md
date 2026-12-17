# P2.C11 持久化 Pipeline Cache Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal** 交付[此 change 的 OpenSpec](../../../openspec/changes/p2-11-add-pipeline-cache/proposal.md)约定的持久化 Pipeline Cache。

**Architecture** 由 Vulkan device 可选管理缓存，调用方提供文件路径，默认关闭磁盘写入。应用文件仅承载带版本和设备身份的 driver blob；先解析兼容性，再交给 Vulkan。

**Tech Stack** C++17、Vulkan 1.3、Fake RHI、CMake、CTest。

---

## 文件与测试入口

- `Core/RHI/Public/Sparrow/RHI/Types.h`
- `Core/Backends/Vulkan/Private/VulkanPipelineCache.h`
- `Core/Backends/Vulkan/Private/VulkanPipelineCache.cpp`
- `Core/Backends/Vulkan/Private/VulkanPipeline.cpp`
- `Core/Backends/Vulkan/Private/VulkanPipelineApi.h`
- `Core/Backends/Vulkan/Private/VulkanDevice.cpp`
- `Tests/Backends/Vulkan/PipelineCacheTests.cpp`
- `Tests/RHI/PipelineCacheTests.cpp` 和 `Tests/CMakeLists.txt` 注册针对性 CPU 测试。复用 TestHarness 与 Fake fixture。

### Task 1 建立本 change 的 Red 测试

- [ ] 在 `Tests/RHI/PipelineCacheTests.cpp` 写入用例 1「缓存损坏或不匹配」。测试输入为读取截断文件或 UUID 匹配失败的文件，断言用空缓存继续创建 pipeline，记录诊断。
- [ ] 在 `Tests/RHI/PipelineCacheTests.cpp` 写入用例 2「并行创建和保存」。测试输入为两个线程创建 pipeline，同时请求序列化，断言cache 访问受同一互斥保护，仍可返回可用 pipeline。
- [ ] 在 `Tests/RHI/PipelineCacheTests.cpp` 写入用例 3「保存失败」。测试输入为正式缓存已存在时注入替换失败，断言旧缓存可读，临时文件回收，诊断可定位路径。
- [ ] 在 `Tests/CMakeLists.txt` 注册 CPU target `sparrow_phase2_pipeline_cache`，关联测试源、各实现依赖与 `unit;contract` 标签。运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_pipeline_cache`，若接口已存在则继续运行 `ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"`。Red 只接受由本 change 的缺失接口或预期行为引起的失败。

### Task 2 读取和兼容性

对应 OpenSpec 1.1。涉及 `Core/RHI/Public/Sparrow/RHI/Types.h`、`Core/Backends/Vulkan/Private/VulkanPipelineCache.h`、`Core/Backends/Vulkan/Private/VulkanPipelineCache.cpp`。

- [ ] 显式字节序解码，校验固定头及 payload 长度；设 64 MiB 读取上限；原生缓存拒绝初始数据时重试空 cache。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_pipeline_cache` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"`。检查本项用空缓存继续创建 pipeline，记录诊断。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 3 创建和并发

对应 OpenSpec 1.2。涉及 `Core/Backends/Vulkan/Private/VulkanPipeline.cpp`、`Core/Backends/Vulkan/Private/VulkanPipelineApi.h`、`Core/Backends/Vulkan/Private/VulkanDevice.cpp`。

- [ ] cache mutex 覆盖 vkCreateGraphicsPipelines 与 vkGetPipelineCacheData；处理 VK_INCOMPLETE 的有界重试。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_pipeline_cache` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"`。检查本项cache 访问受同一互斥保护，仍可返回可用 pipeline。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 4 原子保存

对应 OpenSpec 1.3。涉及 `Core/Backends/Vulkan/Private/VulkanPipelineCache.cpp`、`Tests/Backends/Vulkan/PipelineCacheTests.cpp`。

- [ ] Windows 使用支持替换目标的原子文件操作，关闭时可触发保存；测试在独立临时目录模拟权限错误，默认关闭时不得创建文件。
- [ ] 运行 `cmake --build --preset windows-msvc-debug --target sparrow_phase2_pipeline_cache` 后运行 `ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"`。检查本项旧缓存可读，临时文件回收，诊断可定位路径。与后续 OpenSpec task 共享测试 target 时，在其接口齐备后确认该 target 全绿。

### Task 5 合并前检查

- [ ] 运行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile`。确认完整 Debug 默认构建目标通过。
- [ ] 运行 `openspec.cmd validate p2-11-add-pipeline-cache --strict --no-interactive`，按证据更新 OpenSpec tasks，提交代码和验证结果。
- [ ] 按[执行顺序](../../roadmap/phase-2-production-rhi-plan.md)完成归档和功能分支合并。
