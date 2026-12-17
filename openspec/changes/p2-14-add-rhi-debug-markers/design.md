# Design

## Context

`VulkanDiagnostics.cpp` 已处理 Debug Messenger；现有命令状态机可以判断 Recording。 直接前置为 Phase 1 基线。

## Goals / Non-Goals

**Goals**

- 交付命令标签。
- 交付对象名称。
- 交付可选扩展回退。

**Non-Goals**

- 捕获工具启动和 GPU profiler UI 留在后续阶段。

## Decisions

RHI 暴露命令标签与类型化 debug name。Vulkan 复用当前 debug-utils 扩展的启用结果并按实际加载的函数选择启用；Fake 记录标签顺序以验证平衡。

- **命令标签**。跟踪 labelDepth；Reset 清零；限制空标签或嵌入 NUL；真实 Vulkan 录制 begin/end/insert label。
- **对象名称**。以 RHI 类型化 overload 做 owner 检查，Vulkan 私有层设置对象类型和原生句柄；无扩展时保持同样输入校验。
- **可选扩展回退**。依据加载的函数指针启用相应操作；Fake 记录是否发出后端调用，marker 的合法性不因 build 配置而异。

## Risks / Trade-offs

- 函数指针可能单独缺失，扩展不可用的路径也测试标签平衡。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../docs/testing/phase-2-verification.md)。
