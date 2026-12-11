# Phase 1 Rendering MVP 执行计划

## 1. 阶段目标

Phase 1 交付一个可构建、可测试、可安装的 Windows x64 渲染最小闭环：Sandbox 仅通过 Platform、RHI 和 Renderer 公共接口，使用 Vulkan 1.3 绘制彩色三角形，并能处理窗口 resize、最小化、恢复和正常退出。

本阶段同时建立后续渲染引擎演进所需的模块边界、Backend 隔离、自动化测试和部署基线。Texture、Material、Render Graph、异步资源系统、多图形 API 与 Editor 不进入 MVP 实现范围，保留在后续 Phase。

## 2. Change 交付序列

| 波次 | Change | 交付物 | 独立验收重点 |
|---|---|---|---|
| A | P1.C01 Target-based CMake | target、Preset、CTest 基线 | Debug/Release 配置和最小测试 |
| A | P1.C02 Foundation Diagnostics | Result/Error、日志、断言 | 公共边界无第三方类型 |
| B | P1.C03 Platform Window Contract | Window、事件、NativeHandle | Fake Window 契约测试 |
| B | P1.C05 RHI Core Contracts | 后端无关接口、Fake RHI | 公共接口无 Vulkan 类型 |
| B | P1.C10 Shader Build Step | GLSL 到 SPIR-V 增量构建 | 编译失败与资源路径诊断 |
| C | P1.C04 GLFW Window Backend | GLFW_NO_API 窗口与事件循环 | 无 GPU 窗口 smoke |
| C | P1.C06 Vulkan Instance/Surface | Instance、Validation、Surface | 创建/销毁与 Validation |
| C | P1.C07 Vulkan Device/Queues | 设备选择、Queue、Device | 能力不足时结构化失败 |
| D | P1.C08 Vulkan Swapchain | Swapchain、ImageView、Present | Acquire/Present 状态映射 |
| D | P1.C09 Vulkan Command Submission | Command、Fence、Semaphore | 状态机和超时恢复 |
| E | P1.C11 RHI Buffer Resources | Buffer、Vertex Upload | Fake/Vulkan 统一契约 |
| E | P1.C12 RHI Graphics Pipeline | Shader Module、Pipeline、Draw | Dynamic Rendering Pipeline |
| E | P1.C13 Renderer Frame Lifecycle | Begin/Record/Submit/Present | 两帧上下文和失败一致性 |
| F | P1.C14 Render MVP Triangle | 公共接口绘制三角形 | 应用层 Backend 零泄漏 |
| F | P1.C15 Swapchain Resize | resize、最小化和恢复 | 连续交互与重建稳定性 |
| G | P1.C16 MVP Verification Suite | CPU/GPU/架构验证矩阵 | 300 帧、Validation 零错误 |
| G | P1.C17 MVP Install Package | install、export、ZIP | 干净目录解压运行 |

同一波次只表示可并行准备；实际 apply 前仍须满足每个 change 的显式前置，并保持一次只实施、验证和归档一个 change。

## 3. 依赖关系

```text
P1.C01 -> P1.C02 -> P1.C03 -> P1.C04 --+
                 +-> P1.C05 -----------+-> P1.C06 -> P1.C07 -> P1.C08 --+
                                        |                    +-> P1.C09 --+-> P1.C13 --+
P1.C01 -> P1.C10 -----------------------+                                  |           |
                                                             P1.C09 -> P1.C11 -> P1.C12 +-> P1.C14
                                                                                          -> P1.C15
                                                                                          -> P1.C16
                                                                                          -> P1.C17
```

精确合流关系：C06 依赖 C04+C05；C12 依赖 C10+C11；C13 依赖 C08+C09；C14 依赖 C12+C13。C15、C16、C17 依次串行收敛阶段质量。

## 4. 公共契约冻结点

- 完成 C02 后冻结 Foundation 的错误、日志和断言语义；后续 change 只能扩展错误码，不绕过 Result/Error 边界。
- 完成 C03 后冻结 Window、事件和 NativeWindowHandle 的 Backend 无关形态；GLFW 只存在于 Platform 私有实现。
- 完成 C05 后冻结 MVP RHI 的对象所有权、工厂和 capability query；Vulkan 类型不得进入 Core、Resource、Toolchain 或 Application 公共接口。
- 完成 C09 后冻结 MVP Command List 状态机与同步语义；后续 Buffer、Pipeline 和 Renderer 复用同一契约。
- 完成 C13 后冻结帧生命周期与可恢复状态；C14 只增加 Pass，C15 只扩展 swapchain 恢复流程。
- 完成 C16 后冻结 Phase 1 验证命令、标签和退出码；C17 必须复用同一套验证入口检查安装产物。

冻结表示变更必须回到对应 OpenSpec change 更新规格和依赖影响，不表示公共 API 永不演进。

## 5. 每个 Change 的规范开发流程

1. OpenSpec：复核 proposal、delta spec、design 和 tasks，确认一个 change 只交付一个主要能力。
2. 评审门：确认需求场景、依赖、公共接口、风险与验收命令；未通过评审不得 apply。
3. Superpowers：为该 change 生成独立实施计划，把每个 OpenSpec task 拆成测试先行、约 2～5 分钟且可验证的步骤。
4. Apply：按 Red → Green → Refactor 实施；一次只处理当前 change，不顺带实现后续能力。
5. Verify：运行目标单测、契约/架构检查、适用的 GPU smoke、Debug/Release 构建和 `openspec validate --strict`。
6. Archive：使用 OpenSpec Verify 消除 CRITICAL 问题，同步 delta spec 并归档后，才开始下一个依赖 change。

若实现中发现公共契约或依赖假设错误，应先更新当前 change 的 OpenSpec 工件并重新评审，再继续代码工作。

## 6. Superpowers 计划拆分规则

- 每个 change 对应一个独立计划文件，不把多个 change 合并成大任务。
- 每个步骤明确测试文件、实现文件、预期失败、最小实现和验证命令。
- 每个 OpenSpec task 通常拆成 2～6 个步骤；单步只产生一个可观察结果。
- Backend 无关测试优先使用 Fake；Vulkan 测试单独标记为 GPU/integration，避免阻塞默认 CPU 回归。
- 每个计划末尾必须包含目标测试、完整 CPU 回归、适用 GPU smoke、Debug/Release 和 strict validation。
- 计划只允许引用已评审的当前 change；后续能力以 TODO 或依赖说明记录，不提前实现。

## 7. Phase 1 退出门禁

Phase 1 仅在以下条件全部满足时完成：

- P1.C01–P1.C17 的 OpenSpec task 全部完成、验证通过并归档，主规格已同步。
- Windows x64 Debug 和 Release 可从干净目录通过 Preset 可复现构建。
- 默认 CPU 测试、Fake RHI 契约测试、公共头编译和模块依赖检查全部通过。
- Vulkan Sandbox 可连续运行至少 300 帧，显示彩色三角形并以确定性退出码结束。
- 连续 resize、最小化、恢复和关闭流程通过，且无死循环、崩溃和资源生命周期错误。
- 目标 Debug GPU 流程的 Vulkan Validation error 计数为零。
- Application、Platform 公共接口和 RHI 公共接口不包含 Vulkan 类型；Sandbox 不包含 Vulkan 头或 Backend downcast。
- 安装树和 ZIP 包可在干净临时目录中运行，不依赖源码树或构建树的绝对路径。
- 最终 OpenSpec Verify 不包含 CRITICAL 问题，阶段验证结果和已知限制已记录。

## 8. 当前规划状态与下一步

P1.C01–P1.C17 已具备 proposal、delta spec、design 和 3～8 个可独立验证的 tasks。每个 change 也已有独立的 Superpowers 测试先行实施计划，统一保存在 `docs/superpowers/plans/`；计划按 RED → GREEN → REFACTOR、完整验证和独立提交拆分。在计划评审获批前不开始实现，获批后从 P1.C01 起按依赖顺序逐 change apply、verify 和 archive。
