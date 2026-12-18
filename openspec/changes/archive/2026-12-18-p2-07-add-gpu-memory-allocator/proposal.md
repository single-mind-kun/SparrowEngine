# Proposal

## Why

逐资源 VkDeviceMemory 分配难以扩展，Buffer 与 Texture 需要统一分配策略。

## What Changes

- **分配策略**。Vulkan Buffer 与 Texture应通过单个设备分配器按 host-visible 或 device-local 策略分配。
- **映射与 Flush**。CPU 写入应仅对 host-visible allocation 发生，并处理非 coherent 可见性。
- **分配失败与销毁**。分配器应在资源安全完成后回收 allocation 并先于 VkDevice 释放。

## Capabilities

### New Capabilities

- `gpu-memory-allocation` 提供GPU 内存分配的可验收契约。

### Modified Capabilities

本 change 新增独立能力。

## Impact

- 直接前置为 P2.C01、P2.C04，按 Phase 2 的顺序从最新 `develop` 创建功能分支。
- 代码入口包括 `Core/RHI/Public/Sparrow/RHI/Buffer.h`、`Core/Backends/Vulkan/Private/VulkanAllocator.cpp`、`Core/Backends/Vulkan/CMakeLists.txt`、`Resource/Licenses/THIRD-PARTY-NOTICES.md`。详细文件与测试见 [Superpowers 实施计划](../../../../docs/superpowers/plans/2026-12-17-p2-07-add-gpu-memory-allocator.md)。
