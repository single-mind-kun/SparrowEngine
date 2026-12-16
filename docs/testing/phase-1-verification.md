# Phase 1 验证流程

## 前置

- Windows 10+、Visual Studio 2022、CMake 3.26+、Vulkan SDK 1.3、桌面会话。
- Debug 需要 Khronos Validation Layer。
- PowerShell（`pwsh` 或 Windows PowerShell 5+）。

## CPU-only 命令

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -L "unit|contract|architecture" -LE "gpu|integration"
```

## 完整验证

```powershell
pwsh -File scripts/verify-phase1.ps1          # 完整（含 GPU 与可部署包）
pwsh -File scripts/verify-phase1.ps1 -SkipGpu # 跳过 GPU 与可部署包
pwsh -File scripts/verify-phase1.ps1 -DryRun  # 只打印阶段
```

完整矩阵包含：Debug/Release 构建、CPU 单元与架构测试、安装与打包（`install.layout`、
`install.consumer`、`package.zip`）、GPU smoke（300 帧、缺资产诊断、resize），以及
Release 可部署包解压 smoke，最后 `openspec validate --strict`。

## 退出码

Sandbox 退出码固定：`0` 成功、`2` 参数错误、`3` 初始化失败、`4` 运行时失败、`5` Validation 错误。

## 可部署基线（P1.C17）

安装布局（`cmake --install ... --prefix <prefix>`）：

```
<prefix>/bin/SandBox.exe
<prefix>/lib/*.lib                       # 各第一方静态库
<prefix>/lib/cmake/SparrowEngine/        # find_package 配置 + targets
<prefix>/include/Sparrow/...             # 公共头 + vendored fmt
<prefix>/assets/shaders/*.spv            # 编译后 Shader
<prefix>/licenses/                       # 第三方许可证与声明
```

- Release 包：`build/windows-msvc/SparrowEngine-0.1.0-Windows-x64.zip`（`cpack --preset windows-msvc-release`）。
- 资源定位：Sandbox 默认相对可执行文件解析 `../assets`（安装布局）并回退到同目录 `assets`
  （构建树）；`--asset-root <dir>` 显式覆盖。缺失 Shader 返回退出码 `3` 并在 stderr 输出缺失相对路径。
- 公共 SDK：导出 `sparrow::foundation` / `sparrow::core` / `sparrow::rhi` / `sparrow::renderer`
  （`find_package(SparrowEngine CONFIG)`），不暴露私有 Vulkan Backend。

## 日志

CTest 失败详情见 `build/windows-msvc/Testing/`；Validation 消息经 Foundation 日志输出到 stderr。
