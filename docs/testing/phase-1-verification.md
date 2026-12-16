# Phase 1 验证流程

## 前置

- Windows 10+、Visual Studio 2022、CMake 3.26+、Vulkan SDK 1.3、桌面会话。
- Debug 需要 Khronos Validation Layer。

## CPU-only 命令

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -L "unit|contract|architecture" -LE "gpu|integration"
```

## 完整验证

```powershell
pwsh -File scripts/verify-phase1.ps1          # 完整（含 GPU）
pwsh -File scripts/verify-phase1.ps1 -SkipGpu # 跳过 GPU
pwsh -File scripts/verify-phase1.ps1 -DryRun  # 只打印阶段
```

## 退出码

Sandbox 退出码固定：`0` 成功、`2` 参数错误、`3` 初始化失败、`4` 运行时失败、`5` Validation 错误。

## 日志

CTest 失败详情见 `build/windows-msvc/Testing/`；Validation 消息经 Foundation 日志输出到 stderr。
