# Phase 2 Production RHI 执行计划

以已完成的 Windows x64 Rendering MVP 为基线，逐项交付 Fake/Vulkan 共用的生产 RHI。资源、绑定、上传和同步通过公共接口使用，具体 Vulkan 与第三方 SDK 留在 Vulkan Backend 私有实现。Sandbox 继续作为窗口呈现、resize 和安装的回归入口。

## Change 顺序

按表从上到下实施。前置列列出能力依赖，实际分支始终从前一个 change 已合并的 `develop` 切出。

| ID | OpenSpec 与 Superpowers | 主要交付 | 能力前置 | 合并门禁 |
|---|---|---|---|---|
| P2.C01 | [`p2-01-add-rhi-texture-resources`](../../openspec/changes/archive/2026-12-18-p2-01-add-rhi-texture-resources/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-01-add-rhi-texture-resources.md) | 纹理与图像视图 | Phase 1 | Compile |
| P2.C02 | [`p2-02-add-rhi-sampler-resources`](../../openspec/changes/archive/2026-12-18-p2-02-add-rhi-sampler-resources/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-02-add-rhi-sampler-resources.md) | 采样器 | Phase 1 | Compile |
| P2.C03 | [`p2-03-add-rhi-render-targets`](../../openspec/changes/archive/2026-12-18-p2-03-add-rhi-render-targets/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-03-add-rhi-render-targets.md) | 颜色与深度附件 | P2.C01 | Resources |
| P2.C04 | [`p2-04-add-rhi-resource-views`](../../openspec/changes/archive/2026-12-18-p2-04-add-rhi-resource-views/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-04-add-rhi-resource-views.md) | 资源视图 | P2.C01 | Compile |
| P2.C05 | [`p2-05-add-rhi-binding-layouts`](../../openspec/changes/archive/2026-12-18-p2-05-add-rhi-binding-layouts/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-05-add-rhi-binding-layouts.md) | 绑定布局 | P2.C02、P2.C04 | Compile |
| P2.C06 | [`p2-06-add-rhi-resource-bindings`](../../openspec/changes/archive/2026-12-18-p2-06-add-rhi-resource-bindings/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-06-add-rhi-resource-bindings.md) | 资源绑定 | P2.C04、P2.C05 | Bindings |
| P2.C07 | [`p2-07-add-gpu-memory-allocator`](../../openspec/changes/archive/2026-12-18-p2-07-add-gpu-memory-allocator/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-07-add-gpu-memory-allocator.md) | GPU 内存分配 | P2.C01、P2.C04 | Compile |
| P2.C08 | [`p2-08-add-resource-upload-queue`](../../openspec/changes/archive/2026-12-18-p2-08-add-resource-upload-queue/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-08-add-resource-upload-queue.md) | 批量资源上传 | P2.C07 | Compile |
| P2.C09 | [`p2-09-add-rhi-resource-barriers`](../../openspec/changes/archive/2026-12-18-p2-09-add-rhi-resource-barriers/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-09-add-rhi-resource-barriers.md) | 资源状态与屏障 | P2.C03、P2.C08 | Compile |
| P2.C10 | [`p2-10-add-multi-frame-contexts`](../../openspec/changes/archive/2026-12-18-p2-10-add-multi-frame-contexts/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-10-add-multi-frame-contexts.md) | 多帧上下文 | P2.C06、P2.C09 | Frames |
| P2.C11 | [`p2-11-add-pipeline-cache`](../../openspec/changes/p2-11-add-pipeline-cache/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-11-add-pipeline-cache.md) | 持久化 Pipeline Cache | P2.C05 | Compile |
| P2.C12 | [`p2-12-add-shader-reflection`](../../openspec/changes/p2-12-add-shader-reflection/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-12-add-shader-reflection.md) | Shader 反射 | P2.C05 | Compile |
| P2.C13 | [`p2-13-add-rhi-capability-query`](../../openspec/changes/p2-13-add-rhi-capability-query/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-13-add-rhi-capability-query.md) | 设备能力查询 | Phase 1 | Compile |
| P2.C14 | [`p2-14-add-rhi-debug-markers`](../../openspec/changes/p2-14-add-rhi-debug-markers/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-14-add-rhi-debug-markers.md) | GPU 调试标记 | Phase 1 | Compile |
| P2.C15 | [`p2-15-add-rhi-timestamp-queries`](../../openspec/changes/p2-15-add-rhi-timestamp-queries/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-15-add-rhi-timestamp-queries.md) | GPU 时间戳查询 | P2.C10、P2.C13 | Compile |
| P2.C16 | [`p2-16-add-rhi-conformance-suite`](../../openspec/changes/p2-16-add-rhi-conformance-suite/proposal.md) · [实施步骤](../../docs/superpowers/plans/2026-12-17-p2-16-add-rhi-conformance-suite.md) | Fake 与 Vulkan 契约测试 | P2.C03、P2.C06、P2.C07、P2.C08、P2.C09、P2.C10、P2.C11、P2.C12、P2.C13、P2.C14、P2.C15 | Phase |

C03 的离屏 Vulkan smoke 先用后端私有 fixture 准备布局。C08 用内部 copy/布局操作交付可用的上传队列。C09 统一两处的状态转换，并接入交换图像。C10 在已有双帧模型上增加配置和回收，区分提交完成与呈现完成。

## 每个 Change 的工作流

1. 在最新 `develop` 上创建 `feature/<change>`。打开对应 proposal、delta spec、design 和 tasks 复核接口与前置，以 Superpowers 计划执行小步 Red/Green。需求或接口需要调整时先更新当前 change 的规格和计划。
2. 对新增行为运行定向 CPU 用例。合并前运行表中的门禁和当前 change 的 OpenSpec strict validation。普通 change 使用增量 Debug 构建，关键节点以累计结果覆盖此前 change 的回归。
3. 记录分支提交和门禁结果，核对实现与规格后归档当前 change，将 delta 同步进主规格。提交实现与归档，在功能分支完成所有修改。
4. 切回 `develop`，用 `git merge --no-ff feature/<change>` 生成合并提交。核对 `git diff --exit-code feature/<change> HEAD`；若目标树不同，在合并树重跑对应门禁。
5. 用 `git push origin develop:develop` 推送合并提交，确认 `origin/develop` 与本地 `develop` 一致，再创建下一个分支。

每次验证失败都在当前 change 内处理。任何检查点都可以为明确风险追加受影响的单测或 smoke，基于失败输出修复后再继续。

## 阶段完成条件

C16 在包含全部 Phase 2 代码的树上通过 [Phase 门禁](../testing/phase-2-verification.md)，Fake 与 Vulkan 运行同一套必需契约，目标 Debug GPU 场景无 Validation error，Release ZIP 在干净目录启动。合并至 `develop` 后核对合并树并在 README 更新 Phase 2 状态。
