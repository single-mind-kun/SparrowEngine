# Design

## Context

`VulkanPipelineApi.h` 已有 cache 参数，`VulkanPipeline.cpp` 当前传 VK_NULL_HANDLE。 直接前置为 P2.C05。

## Goals / Non-Goals

**Goals**

- 交付读取和兼容性。
- 交付创建和并发。
- 交付原子保存。

**Non-Goals**

- 缓存只为当前驱动和配置提供重启复用。

## Decisions

由 Vulkan device 可选管理缓存，调用方提供文件路径，默认关闭磁盘写入。应用文件仅承载带版本和设备身份的 driver blob；先解析兼容性，再交给 Vulkan。

- **读取和兼容性**。显式字节序解码，校验固定头及 payload 长度；设 64 MiB 读取上限；原生缓存拒绝初始数据时重试空 cache。
- **创建和并发**。cache mutex 覆盖 vkCreateGraphicsPipelines 与 vkGetPipelineCacheData；处理 VK_INCOMPLETE 的有界重试。
- **原子保存**。Windows 使用支持替换目标的原子文件操作，关闭时可触发保存；测试在独立临时目录模拟权限错误，默认关闭时不得创建文件。

## Risks / Trade-offs

- 缓存损坏和无写权限均可回退，单次保存使用同目录临时文件，防止正式缓存部分写入。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../docs/testing/phase-2-verification.md)。
