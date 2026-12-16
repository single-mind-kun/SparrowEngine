# Design

## Context

前序 change 各自有局部测试，但 Phase 1 缺少统一标签、架构泄漏检查、固定帧应用模式和 Validation 错误门禁。

## Goals / Non-Goals

**Goals:** 分层 CTest；公共边界扫描；固定帧 Sandbox；Validation 失败传播；一套文档化验证命令。

**Non-Goals:** 不建立云 GPU CI、不做性能基准、不承诺像素级黄金图跨硬件一致。

## Decisions

1. CTest 标签：unit/architecture 默认无 GPU；integration 可需窗口；gpu 明确需 Vulkan；smoke 表示端到端。
2. 架构检查扫描 RHI Public 和 Application 源码中的 Vulkan include、`Vk` 标识和具体 Backend include，并编译独立 consumer。
3. Sandbox 支持 `--frames N` 和 `--headless` 不加入；固定帧仍创建真实窗口，完成后正常走关闭路径。
4. Validation callback 把错误计数记录在 Vulkan diagnostics；应用退出时错误数非零返回专用非零退出码。
5. 提供 CMake/PowerShell 聚合命令，CPU 门禁与本机 GPU 门禁分开报告。

## Risks / Trade-offs

- **[Risk] 文本扫描误报** → 限定目录和明确允许列表，编译 consumer 作为第二证据。
- **[Risk] GPU smoke 在无桌面环境失败** → 标签隔离，不把环境缺失伪装成单元测试失败。
- **[Trade-off] 不做截图黄金图** → 三角形可见性先由运行和 Draw 记录验证，后续跨后端测试再引入图像比较。

## Migration Plan

整理测试标签；新增架构脚本；实现固定帧参数和错误退出；添加 GPU smoke；记录 Debug/Release/CPU/GPU 完整命令。
