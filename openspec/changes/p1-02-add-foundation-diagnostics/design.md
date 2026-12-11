# Design

## Context

现有 `SpLog` 位于 Platform，公共头直接包含 spdlog 类型；项目没有统一 Result/Error 或断言策略。后续 Platform、RHI 和 Toolchain 都需要在不形成反向依赖的情况下报告错误。

## Goals / Non-Goals

**Goals:** 建立 `sparrow_foundation`；提供后端无关日志 facade、Error/Result 和断言；保留 CPU-only 可测性。

**Non-Goals:** 不实现异常框架、堆栈回溯、遥测服务、异步日志配置 UI 或跨进程日志。

## Decisions

1. `Core/Foundation` 是最低层第一方库，只依赖 STL；spdlog 作为私有实现依赖。
2. `Error` 使用稳定错误类别、消息和可选上下文；`Result<T>` 以显式检查为主，不用异常表达预期失败。
3. 日志 API 使用引擎自己的 `LogLevel` 和格式化入口，源位置由宏或 `std::source_location` 兼容封装提供；不把 spdlog 类型放入 Public。
4. Debug 断言记录后终止；Release 不执行带副作用的断言表达式。不可恢复错误和普通 Result 错误保持分离。
5. 现有日志宏先提供兼容转发，调用方迁移完成后再单独决定是否删除旧名称。

6. 日志 facade 提供 fmt 可变参数格式化（已批准的范围扩展）

现有 `SpLog*` 宏在 Platform 内部约 40 处使用 spdlog 风格的 `{0}` 格式化字符串加可变参数。为把这些调用点原样转发到 Foundation 且彻底移除 Platform 公共头的 spdlog 类型，本 change 允许 Foundation 日志 facade 增加 `SP_LOG_TRACE/DEBUG/INFO/WARNING/ERROR(fmt, ...)` 可变参数宏，使用 vendored fmt（`Platform/External/spdlog/fmt/bundled/`）在调用点格式化后写入 `WriteLog`。

约束：Foundation 公共头中不得出现 `spdlog`、`vulkan` 或 `GLFW` 字面量（公共边界扫描仅检查这三个 token）；fmt 视为独立的格式化库依赖进入 Foundation 公共头，其 include 路径以不出现 `spdlog` 字面量的形式提供。`spdlog` 仍仅作为 Foundation 默认 sink 的私有实现依赖。

## Risks / Trade-offs

- **[Risk] Result 模板增加编译复杂度** → MVP 只支持值、无值和移动类型所需最小集合。
- **[Risk] 日志迁移影响大量调用点** → 保留兼容宏并用编译测试证明公共 spdlog 泄漏已消除。
- **[Trade-off] 暂不支持自定义 sink 配置** → 使用控制台 sink，后续 Profiling/Tooling change 扩展。

## Migration Plan

创建 Foundation target 与测试；实现 Error/Result；迁移日志实现；让 Platform/Core/Sample 改链 Foundation；运行公共头独立编译和回归测试。
