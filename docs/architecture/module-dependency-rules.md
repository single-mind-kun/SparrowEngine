# SparrowEngine 模块依赖规则

## 1. 目的

本文定义 SparrowEngine 的模块边界和依赖约束。所有新 target、公共头文件和第三方依赖必须符合这些规则。规则的目标是消除隐式依赖、阻止图形后端泄漏，并让每个模块可以独立构建和测试。

## 2. 目标模块

长期 target 命名如下：

```text
sparrow_foundation
sparrow_platform
sparrow_rhi
sparrow_backend_vulkan
sparrow_backend_d3d12
sparrow_backend_metal
sparrow_render_graph
sparrow_resource_format
sparrow_resource_runtime
sparrow_renderer
sparrow_render_scene
sparrow_profiling
sparrow_shader_compiler
sparrow_asset_cooker
sparrow_asset_packer
SparrowSandbox
SparrowEditor
```

具体 target 在对应 OpenSpec change 中逐步创建；本文不要求 MVP 一次性建立所有空模块。

## 3. 允许的依赖

| 模块 | 允许依赖 |
|---|---|
| Foundation | C++ 标准库、明确批准的基础第三方库 |
| Platform | Foundation、窗口或操作系统第三方库 |
| RHI | Foundation |
| Backend | Foundation、Platform、RHI、对应图形 SDK |
| Resource Format | Foundation |
| Resource Runtime | Foundation、Platform、RHI、Resource Format |
| Render Graph | Foundation、RHI |
| Renderer | Foundation、RHI、Render Graph、Resource Format |
| Render Scene | Foundation、RHI、Renderer、Resource Format |
| Profiling | Foundation、RHI、Platform |
| Toolchain | Foundation、Resource Format、工具专用第三方库 |
| Application | 需要组装的 Platform、Renderer、Resource、Backend |

## 4. 禁止的依赖

- Foundation 不得依赖 Platform、RHI、Renderer、Resource、Toolchain 或 Application。
- Platform 不得依赖 RHI、Renderer、Resource、Toolchain 或 Application。
- RHI 不得依赖 Platform、具体 Backend、Renderer、Resource 或 Application。
- Backend 不得依赖 Renderer、Render Scene、Toolchain 或 Application。
- Resource 不得依赖 Application。
- Toolchain 不得依赖 Application，也不得成为运行时动态库的必需依赖。
- Renderer 不得包含具体 Backend 的公共或私有头文件。
- 公共头文件不得通过聚合头文件隐式引入第三方 SDK。

## 5. 图形后端隔离

- RHI 公共头文件禁止声明或返回 `Vk*`、`ID3D12*`、Objective-C/Metal 类型。
- Platform 通过受控的 `NativeWindowHandle` 表达窗口系统信息，Backend 负责把它转换为图形 API Surface。
- Application 通过 Backend Factory 或注册表选择后端，不得直接把后端对象传入 Renderer。
- 后端扩展信息必须通过 RHI Capability、Limit 或明确的扩展查询接口提供。
- 如确实需要暴露原生对象，只能通过单独的可选 Native Interop 接口，不得污染主 RHI API。

## 6. CMake 规则

- 每个模块使用独立 target。
- 使用 `target_include_directories` 区分 `PUBLIC`、`PRIVATE` 和 `INTERFACE`。
- 使用 `target_link_libraries` 表达依赖传播，不使用全局 `link_libraries`。
- 编译定义通过 `target_compile_definitions` 添加。
- 编译选项通过 `target_compile_options` 添加，第三方库不继承项目的 warnings-as-errors。
- 图形 SDK 使用 imported target，例如 `Vulkan::Vulkan`。
- 禁止新增全局 `include_directories`、`link_directories` 和 `add_definitions`。
- CMake option 统一使用 `SPARROW_` 前缀。
- 所有第一方 target 统一使用 `sparrow::` alias，Application executable 除外。
- 测试必须通过 CTest 注册，并使用标签区分 `unit`、`integration`、`gpu` 和 `smoke`。

## 7. 公共头文件规则

- 公共头文件只能包含同层或允许依赖层的公共头文件。
- 能前置声明的类型不通过公共头文件包含完整定义。
- 所有权必须由 `unique_ptr`、`shared_ptr` 或显式 Handle 表达，禁止不明确的裸指针所有权。
- API 中的错误必须使用统一 Result/Error 模型或明确文档化的返回状态。
- Public API 的枚举和描述符必须保持后端中立。
- 不使用全局平台或图形 API 宏决定公共类型布局。

## 8. 测试边界

- Foundation、RHI 描述符、Render Graph 编译和资源格式应提供 CPU-only 单元测试。
- Renderer 应通过 Fake RHI 验证命令编排，不要求真实 GPU。
- 每个具体 Backend 运行同一套 RHI conformance tests。
- GPU 测试单独标记，普通单元测试失败不得被 GPU 环境缺失掩盖。
- Application smoke test 验证端到端运行，但不能替代模块测试。

## 9. 依赖规则验证

Phase 2 的配置、编译和规格核对在每个 change 执行。涉及模块结构的 change 同时执行对应公共边界检查，完整 CPU 回归按 [Phase 2 检查点](../testing/phase-2-verification.md)集中运行。

每个涉及模块结构的 change 至少执行：

1. CMake 配置和构建。
2. 目标模块测试。
3. 按阶段规定的门禁执行完整 CPU 测试。
4. 公共头文件包含检查。
5. 后端类型泄漏搜索。
6. OpenSpec requirement 与实现映射检查。

如果一个 change 需要违反本规则，必须先更新架构设计并获得明确批准，不能在实现中静默添加例外。
