# Design

## Context

Device/Queue 已存在，但尚无 API 无关命令与同步对象。MVP 需要一条图形 Queue、每帧 Command List、二进制 Semaphore 和 Fence。

## Goals / Non-Goals

**Goals:** 最小 Command List 状态机；Vulkan Command Pool/Buffer；Fence/Semaphore；Queue Submit。

**Non-Goals:** 不支持 secondary command buffer、timeline semaphore、async compute 或多线程 pool。

## Decisions

1. RHI 明确定义 Initial、Recording、Executable、Pending 状态，公共层先拒绝非法转换。
2. 每个 Command List 由创建它的 Command Pool 管理；MVP 每帧一个 primary buffer。
3. Fence 暴露 Wait(timeout)、IsSignaled、Reset；Semaphore 只用于 Queue 间 GPU 同步，不提供 CPU wait。
4. Queue Submit 描述符使用 span 列出等待/信号同步对象和 Command List；Backend 转换为 Vulkan submit。
5. Pending Command List 只能在关联 Fence 完成后 reset/回收，Fake Backend 复现相同规则。

## Risks / Trade-offs

- **[Risk] 错误状态机造成资源永久 Pending** → 每条失败路径测试状态恢复和错误上下文。
- **[Risk] Device lost** → 映射为致命 Backend error，Renderer 停止提交。
- **[Trade-off] 二进制同步对象较多** → 符合 MVP，Phase 2 再评估 timeline semaphore。

## Migration Plan

扩展 RHI；实现 Fake 状态机测试；实现 Vulkan Pool/List/Fence/Semaphore；完成 Queue submit 集成测试；后续 Renderer 只依赖 RHI。
