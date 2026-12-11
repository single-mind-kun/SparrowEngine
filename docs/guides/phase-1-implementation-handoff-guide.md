# Phase 1 实施与无上下文交接指南

## 1. 目的

本文用于把 SparrowEngine Phase 1 Rendering MVP 的实施工作交给没有当前对话上下文的人或 Agent。

Phase 1 的 OpenSpec 规划和 Superpowers 实施计划已经完成。执行阶段的核心原则是：一次只实施一个 change，并把实施、独立验证和归档拆成三个明确的授权边界。

## 2. 推荐交付流程

不要一次性下达“实现整个 Phase 1”的任务。P1.C01～P1.C17 存在严格依赖关系，也会修改相同的 CMake、RHI、Renderer 和测试文件。

正确流程如下：

```text
P1.C01 实施
  -> 独立 Verify
  -> 人工确认
  -> Archive
  -> P1.C02 实施
  -> 独立 Verify
  -> 人工确认
  -> Archive
  -> ...
  -> P1.C17
```

每个 change 内部可以由一个控制者负责，并按 Superpowers Task 串行执行：

```text
Implementer
  -> Spec Compliance Review
  -> Code Quality Review
  -> 下一个 Task
```

不要并行派发会修改共享文件的多个实现 Task。前置 change 未完成、验证和归档时，不得开始依赖它的 change。

## 3. 执行资料的优先级

无上下文执行者必须按以下优先级理解需求：

1. 当前 OpenSpec change 的 proposal、delta specs、design 和 tasks。
2. 当前 change 对应的 Superpowers 实施计划。
3. 项目架构和依赖规则。
4. 现有代码习惯。

如果这些来源发生冲突，执行者必须停止并报告冲突，不能自行猜测、扩大范围或静默修改规格。

项目级必读文件：

- `docs/architecture/rendering-engine-vision.md`
- `docs/architecture/module-dependency-rules.md`
- `docs/roadmap/phase-1-rendering-mvp-plan.md`
- `docs/roadmap/rendering-engine-roadmap.md`

change 级资料：

- `openspec/changes/<CHANGE_NAME>/proposal.md`
- `openspec/changes/<CHANGE_NAME>/design.md`
- `openspec/changes/<CHANGE_NAME>/specs/**/spec.md`
- `openspec/changes/<CHANGE_NAME>/tasks.md`
- `docs/superpowers/plans/<PLAN_FILE>.md`

## 4. 通用实施提示词

将以下内容直接交给执行者，并替换尖括号中的变量。

```text
你将在 SparrowEngine 仓库中实施一个已经完成规划的 OpenSpec change。

仓库基线：
- 工作目录：SparrowEngine 仓库根目录
- 基线提交：<BASELINE_COMMIT>
- 当前 change：<CHANGE_NAME>
- Superpowers 计划：<PLAN_PATH>
- 前置 change：<DEPENDENCY_CHANGES>

开始前必须完成以下检查：

1. 阅读仓库级 AGENTS.md、CLAUDE.md 或其他项目指令（如果存在）。
2. 确认 HEAD 包含基线提交，检查 git status，不覆盖、不删除、不提交与本 change 无关的用户修改。
3. 使用 `superpowers:using-superpowers`。
4. 使用 `superpowers:using-git-worktrees`：
   - 先判断当前是否已经位于隔离 worktree。
   - 未隔离时创建独立 worktree；不要直接在 master/main 上实现。
5. 使用 `openspec-apply-change <CHANGE_NAME>`。
6. 运行：
   - `openspec.cmd list --json`
   - `openspec.cmd status --change "<CHANGE_NAME>" --json`
   - `openspec.cmd instructions apply --change "<CHANGE_NAME>" --json`
7. 读取 apply instructions 返回的全部 contextFiles。
8. 另外完整阅读：
   - `docs/architecture/rendering-engine-vision.md`
   - `docs/architecture/module-dependency-rules.md`
   - `docs/roadmap/phase-1-rendering-mvp-plan.md`
   - `<PLAN_PATH>`

规范优先级：

1. 当前 OpenSpec change 的 specs、design 和 tasks
2. 当前 change 的 Superpowers 实施计划
3. 项目架构和依赖规则
4. 现有代码习惯

如果这些来源发生冲突，停止实施，列出冲突并请求决定；不要自行猜测或静默修改规格。

实施范围：

- 只实施 `<CHANGE_NAME>`。
- 不提前实现后续 change。
- 不顺带重构无关模块。
- 不更改已批准的公共接口、依赖方向或验收范围。
- 如果必须扩大范围，先停止并说明原因。
- 保留所有无关的已有修改和未跟踪文件。

执行方式：

- 使用 `superpowers:subagent-driven-development`，按 `<PLAN_PATH>` 中的 Task 顺序执行。
- 不要并行派发多个实现 Task，以免发生共享文件冲突。
- 每个 Task 使用独立 implementer。
- 每个 Task 完成后依次执行：
  1. Spec Compliance Review
  2. Code Quality Review
- 两类 review 的问题全部修复并复审通过后，才能开始下一个 Task。
- 子执行者必须使用 `superpowers:test-driven-development`。

强制 TDD：

1. 先写一个只证明当前行为缺失的最小测试。
2. 运行测试并观察它以预期原因失败。
3. 如果测试直接通过或因拼写、配置等错误失败，修正测试并重新观察正确 RED。
4. 只写让当前测试通过的最小生产代码。
5. 运行目标测试，确认 GREEN。
6. 运行相关回归测试。
7. 仅在 GREEN 后重构，并再次运行测试。
8. 没有观察到正确 RED，不得声称使用了 TDD。

任务状态规则：

- 只有实现、目标测试、相关回归和计划要求的验证全部通过后，才把对应 OpenSpec checkbox 从 `[ ]` 改为 `[x]`。
- 每更新一个 checkbox 后重新运行：
  `openspec.cmd instructions apply --change "<CHANGE_NAME>" --json`
- 确认进度确实增加后再继续。
- 不得将部分完成、跳过或延期的任务标记为完成。

提交规则：

- 按 Superpowers 计划中的提交点进行小提交。
- 每个提交只包含当前 Task 的文件。
- 提交前检查 `git diff` 和 `git status`。
- 不提交构建产物、临时文件或无关用户文件。
- 不 squash 或改写已有提交，除非明确获得授权。

完成条件：

- 当前 change 的全部 OpenSpec tasks 已完成。
- Superpowers 计划中的所有步骤已执行。
- Debug/Release、单元测试、架构检查和适用的 GPU 测试全部通过。
- `openspec.cmd validate "<CHANGE_NAME>" --type change --strict --json --no-interactive`
  返回 valid=true、issues 为空。
- 没有新增后端类型泄漏和非法模块依赖。
- 没有未说明的跳过项、测试失败或已知回归。

遇到以下情况必须暂停并报告：

- 基线测试在修改前就失败。
- 依赖 change 尚未完成或归档。
- OpenSpec、Superpowers 计划和现有代码互相冲突。
- 实现需要超出当前 change 的行为。
- 缺少 SDK、驱动、显示环境或其他外部依赖。
- 无法观察正确的 TDD RED。
- 测试结果不稳定或无法重现。
- 需要删除、覆盖或迁移不属于当前 change 的用户文件。

完成后不要自动归档 change。输出完整交接报告：

- worktree 路径和分支
- 基线提交和最终 HEAD
- 完成的 OpenSpec tasks
- 产生的提交列表
- 新增或修改的主要文件
- 执行过的测试及结果
- Debug/Release 构建结果
- GPU/Validation 结果（如适用）
- strict validation 结果
- Spec Review 和 Code Quality Review 结论
- 未解决问题、环境限制和计划偏差
- `git status --short`

完成报告后停止，等待独立 OpenSpec Verify。
```

## 5. P1.C01 首次实施提示词

P1 尚未实施时必须从 P1.C01 开始。以下提示词可以直接使用。

```text
请实施 SparrowEngine OpenSpec change：

`p1-01-establish-target-based-cmake`

目标：
建立 Windows x64 Target-based CMake、CMake Presets、显式 target 依赖和 CTest 基础。不得提前实现 Foundation、RHI、Renderer 或新的 Vulkan 功能。

执行前完整阅读：

- `docs/architecture/rendering-engine-vision.md`
- `docs/architecture/module-dependency-rules.md`
- `docs/roadmap/phase-1-rendering-mvp-plan.md`
- `openspec/changes/p1-01-establish-target-based-cmake/proposal.md`
- `openspec/changes/p1-01-establish-target-based-cmake/design.md`
- `openspec/changes/p1-01-establish-target-based-cmake/specs/engine-build-system/spec.md`
- `openspec/changes/p1-01-establish-target-based-cmake/tasks.md`
- `docs/superpowers/plans/2026-12-10-p1-01-establish-target-based-cmake.md`

必须使用：

- `superpowers:using-superpowers`
- `superpowers:using-git-worktrees`
- `superpowers:subagent-driven-development`
- `superpowers:test-driven-development`
- `openspec-apply-change p1-01-establish-target-based-cmake`

执行要求：

1. 在隔离 worktree 中工作。
2. 运行 OpenSpec status 和 apply instructions，读取返回的全部 contextFiles。
3. 严格按 Superpowers 计划中的 Task 1 -> Task 5 执行。
4. 每个 Task 必须经过 RED -> GREEN -> REFACTOR。
5. 每个 Task 完成后先做 Spec Compliance Review，再做 Code Quality Review。
6. review 问题未修复前不得进入下一 Task。
7. 只在验证证据完整后更新 OpenSpec checkbox。
8. 按计划创建小提交。
9. 不修改运行时渲染逻辑，不提前迁移 Vulkan 类。
10. 不归档 change。

完成门禁：

- OpenSpec 8/8 tasks complete。
- Debug 和 Release 构建通过。
- CTest 全部通过。
- options-off 构建通过。
- 禁止全局 CMake 依赖命令的架构测试通过。
- Vulkan 缺失诊断符合规格。
- strict validation 返回 valid=true。
- 工作树不存在意外修改。

完成后输出提交、测试、构建、OpenSpec 进度和 git status，停止并等待独立 Verify。
```

## 6. 独立 Verify 提示词

实施完成后，最好交给没有参与实现的人或 Agent 进行独立验证。

```text
请独立验证 OpenSpec change：

`<CHANGE_NAME>`

使用 `openspec-verify-change <CHANGE_NAME>`。

要求：

1. 不继续实施功能，不归档 change。
2. 读取 apply instructions 返回的全部 contextFiles。
3. 对照 proposal、delta specs、design、tasks 和实际代码验证：
   - Completeness
   - Correctness
   - Coherence
4. 重新运行必要的构建、目标测试、完整 CPU 回归、架构检查和适用的 GPU/Validation 测试。
5. 不接受仅凭 checkbox 或实现者报告作为完成证据。
6. 为每个 requirement 和 scenario 指出对应实现与测试证据。
7. 将问题分为 CRITICAL、WARNING、SUGGESTION。
8. 有 CRITICAL 或 WARNING 时，给出具体文件、行为和修复建议，不归档。
9. 无阻塞问题时，明确报告是否具备 archive 条件。

输出 Verify 报告后停止。
```

## 7. Archive 提示词

Verify 通过并获得明确确认后，再单独下达归档指令。

```text
请归档已经完成验证的 OpenSpec change：

`<CHANGE_NAME>`

使用 `openspec-archive-change <CHANGE_NAME>`。

归档前确认：

- 所有 tasks 已完成。
- 最新 Verify 没有 CRITICAL 或未处理的 WARNING。
- strict validation 通过。
- 当前工作树没有无关修改。
- delta specs 应同步进入 `openspec/specs/`。

归档后报告：

- change 的归档路径
- 新增或修改的主 specs
- strict validation 结果
- Git 提交
- 下一个允许开始的依赖 change

不要自动开始下一个 change。
```

## 8. 后续 change 的启动条件

每次启动下一个 change 前检查：

- 所有直接前置 change 已完成 Apply、Verify 和 Archive。
- 前置能力已经出现在 `openspec/specs/` 中。
- 当前分支包含前置 change 的代码和归档提交。
- 基线构建和测试通过。
- 当前 change 的 OpenSpec 工件和 Superpowers 计划仍与代码基线一致。

例如 P1.C02 的启动条件是 P1.C01 已归档，并且主规格中存在已验收的构建系统能力。P1.C06 必须等待 P1.C04 和 P1.C05 都完成归档。

## 9. 交接质量检查清单

交给无上下文执行者前，确认提示词包含：

- [ ] 仓库和基线提交。
- [ ] 唯一明确的 change 名称。
- [ ] 对应 Superpowers 计划路径。
- [ ] 所有直接依赖及其完成状态。
- [ ] 必读架构和 OpenSpec 文件。
- [ ] 明确的 TDD 顺序。
- [ ] 明确的 scope 和禁止事项。
- [ ] checkbox 更新规则。
- [ ] Debug/Release、CPU/GPU 和 strict validation 门禁。
- [ ] 提交粒度和工作树要求。
- [ ] 遇到冲突或范围扩张时的停止条件。
- [ ] 实施完成后不得自动归档。
- [ ] 最终报告必须包含的证据。

## 10. 最终原则

实施、独立验证和归档应保持为三个独立授权边界：

```text
Implement != Verify != Archive
```

这种拆分可以避免执行者提前实现后续能力、错误勾选任务，或把尚未验收的行为同步进 `openspec/specs/`。
