# Proposal

## Why

Device 和 Queue 就绪后，Renderer 仍缺少记录 GPU 命令、提交工作和等待完成的后端无关入口。需要建立最小 Command Pool/List 和同步对象，支撑 Buffer 上传与帧提交。

## What Changes

- 定义最小 RHI Command List、Fence 和 Semaphore 契约。
- 在 Vulkan Backend 创建和回收 Command Pool/Command Buffer。
- 支持命令开始、结束、Queue Submit、Fence Wait/Reset。
- 定义一次性提交和帧提交所需的同步错误行为。
- 提供 Fake RHI 测试和 Vulkan 提交集成测试。

## Capabilities

### New Capabilities

- `vulkan-command-submission`: 定义 Vulkan 命令记录、队列提交和 CPU/GPU 同步行为。

### Modified Capabilities

无。

## Impact

- 扩展 RHI 最小命令与同步接口并新增 Vulkan 实现。
- P1.C11 和 P1.C13 依赖本 capability。
