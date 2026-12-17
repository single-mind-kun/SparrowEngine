# Phase 2 验证流程

在 Windows x64、Visual Studio 2022 C++ 工具链、CMake 3.26+ 和 Vulkan SDK 环境中运行。涉及 GPU 的门禁使用可呈现的桌面会话，且 Debug 环境安装 Khronos Validation Layer。脚本默认执行 Compile，可以从仓库任意目录通过脚本绝对路径调用。

| 门禁 | 执行时点 | 检查范围 |
|---|---|---|
| Compile | 普通 change 合并前 | 配置与增量编译完整 Debug 默认目标，覆盖库、Sandbox、新旧测试目标的编译与链接 |
| Resources | C03 合并前 | Compile、Debug CPU/架构回归、Vulkan 离屏颜色和深度 smoke、MVP 三角形 smoke |
| Bindings | C06 合并前 | Compile、Debug CPU/架构回归、真实 Vulkan descriptor draw 与离屏回归 |
| Frames | C10 合并前 | Compile、Debug CPU/架构回归、VMA/staging/barrier 的 GPU smoke、300 帧和 resize |
| Phase | C16 完成时 | Debug CPU/GPU、Release 编译与完整 CTest、Fake/Vulkan conformance、结构化 Validation 结果、安装消费者、解压的 Release ZIP 启动与全部 OpenSpec strict validation |

```powershell
# 普通 change 的每日入口
powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile

# 到达对应 Git 合并点时运行其一
powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Resources
powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Bindings
powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Frames
powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Phase
```

`-DryRun` 可与任一门禁组合，只列出将执行的命令。各实施计划提供该 change 的定向 Red/Green 命令。每个 change 在自己的分支上通过 OpenSpec strict validation，例如 `openspec.cmd validate p2-01-add-rhi-texture-resources --strict --no-interactive`。Windows PowerShell 通过 `openspec.cmd` 调用 npm 安装的 CLI。

## 选择测试与保留证据

- 普通 change 用其 CPU/Fake 用例确认新增行为，只对受影响测试 target 执行 Red/Green。涉及同步、生命周期或 Vulkan 错误处理且出现回归风险时，在当前分支额外运行受影响的 GPU smoke。
- 关键节点使用已缓存的 Debug build tree 做增量编译，然后运行累计 CPU/架构回归。脚本执行表中的 GPU 用例，按全名匹配，缺少对应测试会报错。CPU 回归覆盖现有 shader、assert 和 architecture 等独立标签。
- 最终门禁首次加入并检查 `rhi.conformance-fake` 与 `rhi.conformance-vulkan`；Vulkan 套件应报告每个可选能力的跳过原因，必需 Vulkan 场景或 Validation 失败会阻止阶段完成。安装与打包在 Release 执行一次。
- 门禁记录包含 change、被测 commit、编译配置、测试结果及 GPU 上的 SDK/驱动与可选能力跳过情况。CTest 详细日志在 `build/windows-msvc/Testing/Temporary/`。验证前和合并后树一致时可以复用同一份证据。

查看 [Phase 2 执行计划](../roadmap/phase-2-production-rhi-plan.md)与 [Phase 1 验证基线](phase-1-verification.md)。
