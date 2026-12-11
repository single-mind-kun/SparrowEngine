# P1.C17 MVP Install Package Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 生成包含运行程序、库、公共头、Shader、资源和许可证的标准安装树与可独立运行的 Windows x64 ZIP。

**Architecture:** GNUInstallDirs 定义稳定布局；导出 target 只暴露公共依赖。Sandbox 以可执行文件为基准解析 `../assets`，`--asset-root` 可覆盖；CPack ZIP 内容由 Release install 产生。

**Tech Stack:** CMake install/export、GNUInstallDirs、CMakePackageConfigHelpers、CPack ZIP、PowerShell、CTest。

---

## 文件结构

- 前置：P1.C16 已验证归档。
- 创建：`cmake/SparrowInstall.cmake`、`cmake/SparrowEngineConfig.cmake.in`、`LICENSES/THIRD_PARTY.md`、`Tests/CMake/{CheckInstallTree,CheckPackageContents}.cmake`、`Tests/InstallConsumer/CMakeLists.txt`/`main.cpp`、`Foundation/Public/Sparrow/Foundation/AssetPath.h`、`Foundation/Private/AssetPath.cpp`、`scripts/smoke-package.ps1`。
- 修改：各 target CMake、Sandbox args、`CMakePresets.json`、根 CMake/CPack、`tasks.md`。

### Task 1: 标准 install layout

**Files:** Create install helper/layout check/licenses; Modify module CMake.

- [ ] **Step 1: 写空目录结构失败测试**

Run: `cmake --install build/windows-msvc --config Release --prefix build/install-test; cmake -DINSTALL_ROOT=build/install-test -P Tests/CMake/CheckInstallTree.cmake`
Expected: FAIL，缺少一个或多个 `bin/lib/include/Sparrow/assets/licenses` 内容。

- [ ] **Step 2: 固定检查清单**

脚本要求 `bin/SparrowSandbox.exe`、引擎库、`include/Sparrow/{Foundation,Platform,RHI,Renderer}`、两个 `.spv`、`THIRD_PARTY.md` 及已使用第三方组件的许可证副本；同时禁止空文件和源码绝对路径文本。

- [ ] **Step 3: 写最小 install rules**

include GNUInstallDirs；runtime→`${CMAKE_INSTALL_BINDIR}`，archive→lib，Public headers→`include/Sparrow`，SPIR-V→`assets/shaders`，licenses→`licenses`；targets 加入 `SparrowEngineTargets` export，并用 `BUILD_INTERFACE/INSTALL_INTERFACE` include。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake --build --preset windows-msvc-release; cmake --install build/windows-msvc --config Release --prefix build/install-test; cmake -DINSTALL_ROOT=build/install-test -P Tests/CMake/CheckInstallTree.cmake`
Expected: install 和清单检查通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add CMakeLists.txt cmake Foundation Core Platform Sample Resource LICENSES Tests/CMake openspec/changes/p1-17-add-mvp-install-package/tasks.md
git commit -m "build: install mvp runtime and development files"
```

### Task 2: 安装后 `find_package` consumer

**Files:** Create config template/consumer; Modify export rules.

- [ ] **Step 1: 写 consumer**

```cmake
find_package(SparrowEngine CONFIG REQUIRED)
add_executable(install_consumer main.cpp)
target_link_libraries(install_consumer PRIVATE Sparrow::foundation Sparrow::platform Sparrow::rhi Sparrow::renderer)
```

```cpp
#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/Backend.h>
int main(){ sparrow::Result<int> result{0}; return result.Value(); }
```

- [ ] **Step 2: 验证 RED**

Run: `cmake -S Tests/InstallConsumer -B build/install-consumer -DCMAKE_PREFIX_PATH=$PWD/build/install-test`
Expected: FAIL，找不到 package config/export。

- [ ] **Step 3: 写最小 package config**

用 `configure_package_config_file`/`write_basic_package_version_file` 安装 config/version/targets 到 `lib/cmake/SparrowEngine`；为四个公共 target 设置 `EXPORT_NAME foundation/platform/rhi/renderer`，export namespace `Sparrow::`。具体 Vulkan Backend target 不在公共 consumer 必需链上。

- [ ] **Step 4: 验证 GREEN 和私有依赖**

Run: `cmake -S Tests/InstallConsumer -B build/install-consumer -DCMAKE_PREFIX_PATH=$PWD/build/install-test; cmake --build build/install-consumer --config Release; rg -n "Vulkan::Vulkan|glfw" build/install-test/lib/cmake/SparrowEngine/SparrowEngineTargets.cmake`
Expected: consumer 构建；扫描不在 foundation/rhi/renderer 的 INTERFACE 链发现私有 Backend 依赖。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add cmake Tests/InstallConsumer openspec/changes/p1-17-add-mvp-install-package/tasks.md
git commit -m "build: export installed sparrow targets"
```

### Task 3: 独立资产根与缺失资源诊断

**Files:** Create asset path resolver/tests; Modify Sandbox args/init.

- [ ] **Step 1: 写解析和缺失文件测试**

```cpp
SP_TEST(default_asset_root_is_relative_to_executable) {
    SP_CHECK(ResolveAssetRoot("C:/pkg/bin/SparrowSandbox.exe",std::nullopt)==Path("C:/pkg/assets"));
}
SP_TEST(missing_shader_reports_relative_path) {
    auto r=LoadRequiredAsset(FakeFs{},Path("assets/shaders/MvpTriangle.vert.spv"));
    SP_CHECK(!r && r.ErrorValue().message.find("assets/shaders/MvpTriangle.vert.spv")!=std::string::npos);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R foundation.asset-path`
Expected: FAIL，仍依赖编译期源码根或 resolver 不存在。

- [ ] **Step 3: 写最小 resolver**

默认根为 canonical executable parent 的 `../assets`；`--asset-root <path>` 覆盖。TrianglePass 接受 asset root/reader 并拼相对 shader 路径；缺失返回 `NotFound`、message 含相对路径，Sandbox 返回初始化 exit 3。

- [ ] **Step 4: 验证 GREEN 和安装目录启动**

Run: `$sandboxExe=(Resolve-Path 'build/install-test/bin/SparrowSandbox.exe').Path; ctest --preset windows-msvc-debug -R foundation.asset-path; Push-Location $env:TEMP; & $sandboxExe --frames 1; Pop-Location`
Expected: 单测和非仓库工作目录启动成功。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Foundation Core/Renderer Sample Tests openspec/changes/p1-17-add-mvp-install-package/tasks.md
git commit -m "feat: resolve installed runtime assets"
```

### Task 4: CPack ZIP 与 package preset

**Files:** Modify root CMake/CMakePresets; Create package content check.

- [ ] **Step 1: 运行缺失 package preset**

Run: `cmake --build --preset windows-msvc-release; cpack --preset windows-msvc-release`
Expected: FAIL，package preset/CPack 配置不存在。

- [ ] **Step 2: 写包名/内容断言**

检查脚本要求恰好一个 `SparrowEngine-<version>-windows-x64.zip`，非空，解压后有单一顶层目录且内容匹配 Release install layout，不含 Debug PDB/源码/build 路径。

- [ ] **Step 3: 写最小 CPack 配置**

设置 project semver、`CPACK_GENERATOR ZIP`、system name `windows-x64`、package file name；添加 package preset 指向 `windows-msvc`、configuration Release、输出 `build/packages`，include CPack 放在所有 install rules 后。

- [ ] **Step 4: 验证 GREEN**

Run: `cpack --preset windows-msvc-release; cmake -DPACKAGE_DIR=build/packages -P Tests/CMake/CheckPackageContents.cmake`
Expected: ZIP 生成且内容/配置检查通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add CMakeLists.txt CMakePresets.json cmake Tests/CMake openspec/changes/p1-17-add-mvp-install-package/tasks.md
git commit -m "build: package windows mvp as zip"
```

### Task 5: 干净临时目录解压 smoke

**Files:** Create `scripts/smoke-package.ps1`; Modify verification docs.

- [ ] **Step 1: 写 smoke 的 dry-run/失败入口**

Run: `pwsh -File scripts/smoke-package.ps1 -Package build/packages/missing.zip`
Expected: 在脚本完成后必须 FAIL，并明确 missing package；创建前命令也失败。

- [ ] **Step 2: 写最小脚本**

验证 package 存在→用 `New-Item` 创建唯一 `$env:TEMP/SparrowPackageSmoke-<guid>`→Expand-Archive→检查清单→从无关 working directory 启动 `bin/SparrowSandbox.exe --frames 300`，timeout 120 秒→要求 exit 0；finally 删除精确创建的临时目录。

- [ ] **Step 3: 写缺失 Shader 负测试**

第二次解压后删除精确的 vertex `.spv`，启动 `--frames 1`，要求 exit 3 且捕获输出包含 `assets/shaders/MvpTriangle.vert.spv`；不得从仓库补复制资源。

- [ ] **Step 4: 验证 GREEN**

Run: `pwsh -File scripts/smoke-package.ps1 -Package (Get-ChildItem build/packages/SparrowEngine-*-windows-x64.zip | Select-Object -First 1).FullName`
Expected: 300 帧、Validation=0、缺失资源负测试和临时清理均通过。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add scripts docs/testing openspec/changes/p1-17-add-mvp-install-package/tasks.md
git commit -m "test: smoke installed mvp package"
```

### Task 6: Phase 1 最终部署门禁

**Files:** Modify verification script/docs/task status only.

- [ ] **Step 1: 运行完整 Phase 1 验证**

Run: `pwsh -File scripts/verify-phase1.ps1`
Expected: Debug/Release、CPU/GPU、300 帧、resize 全 PASS。

- [ ] **Step 2: 重新 install/package**

Run: `cmake --install build/windows-msvc --config Release --prefix build/install-final; cpack --preset windows-msvc-release`
Expected: clean install 与 ZIP 成功。

- [ ] **Step 3: 运行 consumer 和 package smoke**

Run: `cmake -S Tests/InstallConsumer -B build/install-consumer-final -DCMAKE_PREFIX_PATH=$PWD/build/install-final; cmake --build build/install-consumer-final --config Release; pwsh -File scripts/smoke-package.ps1 -Package (Get-ChildItem build/packages/SparrowEngine-*-windows-x64.zip | Select-Object -First 1).FullName`
Expected: consumer、300 帧和缺失资源诊断全部通过。

- [ ] **Step 4: strict validation 与包清单**

Run: `openspec.cmd validate p1-17-add-mvp-install-package --type change --strict --json --no-interactive; cmake -DINSTALL_ROOT=build/install-final -P Tests/CMake/CheckInstallTree.cmake`
Expected: OpenSpec 有效，清单完整，无绝对源码/build 依赖。

- [ ] **Step 5: 更新 3.2 并提交**

```powershell
git add openspec/changes/p1-17-add-mvp-install-package/tasks.md docs/testing/phase-1-verification.md
git commit -m "docs: record deployable phase one baseline"
```

## 完成门禁

Requirement 映射：安装布局→Task 1；独立定位/缺失诊断→Task 3/5；ZIP→Task 4；解压 smoke→Task 5/6。完成 OpenSpec verify 后再归档 P1.C17，并确认 P1.C01–C17 主规格已同步。
