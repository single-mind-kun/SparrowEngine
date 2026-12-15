# Design

## Context

现有图形对象全部是 Vulkan 具体类，Sample 通过 `dynamic_cast` 获得实现。需要先定义可被 Fake 和 Vulkan 同时实现的最小 RHI，不一次性设计完整现代 API。

## Goals / Non-Goals

**Goals:** 建立 `sparrow_rhi`、核心描述符/接口、Backend 工厂、capability 基础和 Fake Backend。

**Non-Goals:** 不定义 Texture、Descriptor、Render Graph、完整 Pipeline 或多后端插件 ABI。

## Decisions

1. RHI Public 位于 `Core/RHI/Public`，只依赖 Foundation；具体 Backend 在独立 target。
2. MVP 采用不可复制的接口对象和 `unique_ptr` 所有权，资源使用强类型 Handle；不使用裸原生 handle。
3. Backend 工厂通过 `GraphicsBackend` 枚举和注册函数选择实现，未链接实现返回 UnsupportedBackend；动态 DLL 插件延后。
4. 所有预期失败使用 `Result`；无效参数在进入 Backend 前由公共层校验。
5. Fake Backend 记录对象与命令事件，可配置返回错误和 capability，用于后续 Renderer contract tests。

## Risks / Trade-offs

- **[Risk] 过早抽象限制 Vulkan** → 只抽象已被 Phase 1 纵向切片证明需要的能力。
- **[Risk] 虚接口开销** → MVP 以正确边界优先，性能敏感路径在测量后再调整。
- **[Trade-off] 不提供稳定插件 ABI** → 编译期链接后端，但公共工厂签名为未来插件保留入口。

## Migration Plan

创建 RHI/Fake targets；编写公共头独立编译测试；实现工厂和生命周期测试；现有 Vulkan 类暂不删除，后续 change 逐项迁移。
