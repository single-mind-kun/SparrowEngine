# P1.C01 Target-Based CMake Build System Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 将 SparrowEngine 迁移到可通过标准 Windows Presets 配置、使用显式 target 依赖构建并由 CTest 验证的模块化 CMake 基础。

**Architecture:** 根 CMake 只负责项目选项、输出布局和子目录编排；Platform、Core、Sandbox 和测试分别声明自己的 usage requirements。保留现有 `sparrow_platform`、`sparrow_core` 和 `SandBox` 具体 target，通过 `sparrow::platform`、`sparrow::core` alias 提供稳定依赖入口，不在本 change 中重构 Vulkan 代码。

**Tech Stack:** CMake 3.26+、CMake Presets v6、Visual Studio 17 2022 x64、多配置构建、C++17、CTest、Vulkan SDK、GLFW、spdlog、PowerShell。

---

## 执行约束

- 执行前使用 `superpowers:using-git-worktrees` 创建或确认隔离工作树，不直接在 `master` 上实现。
- 使用 OpenSpec change `p1-01-establish-target-based-cmake`；只有验证满足任务描述后才能将对应 checkbox 改为 `[x]`。
- 所有命令从仓库根目录 `D:\changbai\project\learn\SparrowEngine` 或执行时的隔离工作树根目录运行。
- 配置类改动用“先运行失败探针，再写最小配置，再运行成功探针”的方式完成。
- 不修改现有 C++ 运行时逻辑，不移动 Vulkan 类，不引入单元测试框架。

## 文件结构

| 路径 | 操作 | 职责 |
|---|---|---|
| `.gitignore` | 修改 | 忽略标准 `build/` 构建树 |
| `CMakePresets.json` | 创建 | Windows x64 configure/build/test 标准入口 |
| `cmake/SparrowWarnings.cmake` | 创建 | 第一方 target 的编译器告警函数 |
| `CMakeLists.txt` | 修改 | 项目选项、输出布局、子目录编排 |
| `Platform/CMakeLists.txt` | 修改 | Platform usage requirements、alias 和第三方依赖 |
| `Core/CMakeLists.txt` | 修改 | Core usage requirements 和 alias |
| `Sample/SandBox/CMakeLists.txt` | 修改 | Sandbox 显式模块依赖 |
| `Tests/CMakeLists.txt` | 创建 | CTest target 和测试注册 |
| `Tests/BuildSystemSmoke.cpp` | 创建 | 无窗口、无 GPU 的公共依赖 smoke test |
| `Tests/CMake/CheckNoGlobalBuildCommands.cmake` | 创建 | 禁止第一方脚本使用全局依赖命令 |
| `openspec/changes/p1-01-establish-target-based-cmake/tasks.md` | 修改 | 按验证证据更新任务进度 |

### Task 1: 建立 Windows Presets 和项目级构建入口

**Files:**
- Create: `CMakePresets.json`
- Create: `cmake/SparrowWarnings.cmake`
- Modify: `.gitignore`
- Modify: `CMakeLists.txt`
- Modify: `Platform/Private/Graphic/SpVKGraphicContext.cpp`
- Modify: `Platform/Private/Graphic/SpVKDevice.cpp`
- Modify: `Platform/Private/Graphic/SpVKSwapchain.cpp`
- Modify: `openspec/changes/p1-01-establish-target-based-cmake/design.md`
- Modify: `openspec/changes/p1-01-establish-target-based-cmake/tasks.md`

- [ ] **Step 1: 运行 Preset 缺失探针**

Run:

```powershell
cmake --preset windows-msvc
```

Expected: FAIL，提示无法读取 `CMakePresets.json` 或找不到 `windows-msvc` preset。该失败证明标准入口尚不存在。

- [ ] **Step 2: 更新构建目录忽略规则**

将 `.gitignore` 完整替换为：

```gitignore
.idea/
cmake-build-*/
build/
```

- [ ] **Step 3: 创建 Windows 多配置 Presets**

创建 `CMakePresets.json`：

```json
{
  "version": 6,
  "cmakeMinimumRequired": {
    "major": 3,
    "minor": 26,
    "patch": 0
  },
  "configurePresets": [
    {
      "name": "windows-msvc",
      "displayName": "Windows MSVC x64",
      "description": "Configure SparrowEngine with Visual Studio 2022 for x64.",
      "generator": "Visual Studio 17 2022",
      "architecture": {
        "value": "x64",
        "strategy": "set"
      },
      "binaryDir": "${sourceDir}/build/windows-msvc",
      "cacheVariables": {
        "BUILD_TESTING": true,
        "SPARROW_BUILD_EDITOR": false,
        "SPARROW_BUILD_SAMPLES": true
      }
    }
  ],
  "buildPresets": [
    {
      "name": "windows-msvc-debug",
      "displayName": "Build Windows MSVC Debug",
      "configurePreset": "windows-msvc",
      "configuration": "Debug"
    },
    {
      "name": "windows-msvc-release",
      "displayName": "Build Windows MSVC Release",
      "configurePreset": "windows-msvc",
      "configuration": "Release"
    }
  ],
  "testPresets": [
    {
      "name": "windows-msvc-debug",
      "displayName": "Test Windows MSVC Debug",
      "configurePreset": "windows-msvc",
      "configuration": "Debug",
      "output": {
        "outputOnFailure": true
      },
      "execution": {
        "noTestsAction": "error"
      }
    },
    {
      "name": "windows-msvc-release",
      "displayName": "Test Windows MSVC Release",
      "configurePreset": "windows-msvc",
      "configuration": "Release",
      "output": {
        "outputOnFailure": true
      },
      "execution": {
        "noTestsAction": "error"
      }
    }
  ]
}
```

- [ ] **Step 4: 创建第一方告警函数**

创建 `cmake/SparrowWarnings.cmake`：

```cmake
function(sparrow_enable_warnings target_name)
    if(NOT TARGET "${target_name}")
        message(FATAL_ERROR "Cannot enable warnings for missing target: ${target_name}")
    endif()

    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()
```

- [ ] **Step 5: 添加项目选项和多配置输出布局，同时暂时保留旧全局依赖**

将根 `CMakeLists.txt` 完整替换为以下过渡版本。旧全局 include/definition 暂时保留到 Task 4，确保 target 迁移期间每次提交仍可构建：

```cmake
cmake_minimum_required(VERSION 3.26)

project(SparrowEngine LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(SparrowWarnings)
include(CTest)

option(SPARROW_BUILD_SAMPLES "Build SparrowEngine samples" ON)
option(SPARROW_BUILD_EDITOR "Build SparrowEngine editor" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

foreach(config_name IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${config_name}" config_name_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/bin/${config_name}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
endforeach()

# Compatibility settings removed after every first-party target owns its usage requirements.
add_definitions(-DSE_DEFINE_RES_ROOT_DIR=\"${CMAKE_SOURCE_DIR}/Resource/\")

if(WIN32)
    add_definitions(-DSP_ENGINE_PLATFORM_WIN32)
elseif(APPLE)
    add_definitions(-DSP_ENGINE_PLATFORM_MACOS)
elseif(UNIX)
    add_definitions(-DSP_ENGINE_PLATFORM_LINUX)
else()
    message(FATAL_ERROR "Unsupported platform")
endif()

include_directories(Platform/Public)
include_directories(Core/Public)

add_subdirectory(Platform)
add_subdirectory(Core)

if(SPARROW_BUILD_EDITOR)
    add_subdirectory(Editor)
endif()

if(SPARROW_BUILD_SAMPLES)
    add_subdirectory(Sample)
endif()
```

- [ ] **Step 5b: 最小源码兼容性修复（已批准的范围扩展）**

现有 Vulkan 源码使用了 MSVC/C++17 不支持的特性，导致 Debug 构建失败。按 `design.md` Decision 8 做仅限语法层的等价修改：

- 将 `VkLayerProperties availableLayers[availableLayerCount];` 等 8 处变长数组改为 `std::vector<T> name(count);`；把作为输出缓冲的实参改为 `name.data()`。
- 将所有 `.field = value` 指定初始化器改为先 `T info{};` 零初始化、再逐字段赋值；多处结构体实例使用独立变量或局部 lambda。字段取值、条件和 Vulkan 调用顺序必须与修改前等价。
- 不修改公共头文件、函数签名、对象所有权或控制流。

Run:

```powershell
cmake --build --preset windows-msvc-debug
```

Expected: 构建 exit code 0，无 C7555 或 C2131 编译错误。

- [ ] **Step 6: 验证 Preset、配置和 Debug 构建**

Run:

```powershell
cmake --list-presets=configure
cmake --list-presets=build
cmake --list-presets=test
cmake --preset windows-msvc --fresh
cmake --build --preset windows-msvc-debug
```

Expected:

- configure preset 列表包含 `windows-msvc`。
- build preset 列表包含 `windows-msvc-debug` 和 `windows-msvc-release`。
- test preset 列表包含 `windows-msvc-debug` 和 `windows-msvc-release`。
- configure 成功并使用 Visual Studio 17 2022、x64。
- Debug 构建 exit code 0，产物开始进入 `build/windows-msvc/bin/Debug` 和 `build/windows-msvc/lib/Debug`。

- [ ] **Step 7: 标记 OpenSpec 任务 1.2 完成并提交**

在 `openspec/changes/p1-01-establish-target-based-cmake/tasks.md` 中仅将任务 `1.2` 改为 `[x]`，任务 `1.1` 要等全局设置移除后再完成。

按以下三个小提交记录本 Task：

```powershell
git add openspec/changes/p1-01-establish-target-based-cmake/design.md docs/superpowers/plans/2026-12-10-p1-01-establish-target-based-cmake.md
git commit -m "docs: record approved source compatibility scope"

git add Platform/Private/Graphic/SpVKGraphicContext.cpp Platform/Private/Graphic/SpVKDevice.cpp Platform/Private/Graphic/SpVKSwapchain.cpp
git commit -m "fix: make platform sources MSVC C++17 compatible"

git add .gitignore CMakePresets.json cmake/SparrowWarnings.cmake CMakeLists.txt openspec/changes/p1-01-establish-target-based-cmake/tasks.md
git commit -m "build: add standard Windows CMake presets"
```

Expected: commit 成功；工作树中没有这些文件的未提交修改。

### Task 2: 迁移 Platform 到 Target Usage Requirements

**Files:**
- Create: `Tests/CMakeLists.txt`
- Create: `Tests/BuildSystemSmoke.cpp`
- Modify: `CMakeLists.txt`
- Modify: `Platform/CMakeLists.txt`
- Modify: `openspec/changes/p1-01-establish-target-based-cmake/tasks.md`

- [ ] **Step 1: 写入 Platform 公共依赖 smoke test**

创建 `Tests/BuildSystemSmoke.cpp`：

```cpp
#include "Graphic/SpVKCommon.h"
#include "SpLog.h"

#include <type_traits>

static_assert(std::is_class_v<spe::SpLog>);
static_assert(VK_HEADER_VERSION > 0);

int main()
{
    return 0;
}
```

创建 `Tests/CMakeLists.txt`：

```cmake
add_executable(sparrow_build_system_smoke
    BuildSystemSmoke.cpp
)

target_compile_features(sparrow_build_system_smoke PRIVATE cxx_std_17)
target_link_libraries(sparrow_build_system_smoke PRIVATE sparrow::platform)
sparrow_enable_warnings(sparrow_build_system_smoke)

add_test(
    NAME sparrow.build-system-smoke
    COMMAND sparrow_build_system_smoke
)
set_tests_properties(sparrow.build-system-smoke PROPERTIES LABELS "unit;smoke")
```

- [ ] **Step 2: 将 Tests 接入根构建并验证 RED**

在根 `CMakeLists.txt` 最后追加：

```cmake
if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()
```

Run:

```powershell
cmake --preset windows-msvc --fresh
```

Expected: FAIL，CMake 报告 `sparrow::platform` target 不存在。该失败证明 smoke test 能检测稳定 alias 尚未建立。

- [ ] **Step 3: 用 target 级依赖完整替换 Platform 构建脚本**

将 `Platform/CMakeLists.txt` 完整替换为：

```cmake
add_library(sparrow_platform
    Private/SpLog.cpp
    Private/SpWindow.cpp
    Private/Window/SpGLFWwindow.cpp
    Private/SpGraphicContext.cpp
    Private/Graphic/SpVKGraphicContext.cpp
    Private/Graphic/SpVKDevice.cpp
    Private/Graphic/SpVKQueue.cpp
    Private/Graphic/SpVKSwapchain.cpp
)
add_library(sparrow::platform ALIAS sparrow_platform)

target_compile_features(sparrow_platform PUBLIC cxx_std_17)

target_include_directories(sparrow_platform
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)
target_include_directories(sparrow_platform SYSTEM
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/External>"
)

target_compile_definitions(sparrow_platform
    PUBLIC
        $<$<PLATFORM_ID:Windows>:SP_ENGINE_PLATFORM_WIN32>
        $<$<PLATFORM_ID:Darwin>:SP_ENGINE_PLATFORM_MACOS>
        $<$<PLATFORM_ID:Linux>:SP_ENGINE_PLATFORM_LINUX>
)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW documentation" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build GLFW tests" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build GLFW examples" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "Generate GLFW installation target" FORCE)
add_subdirectory(External/glfw)

find_package(Vulkan REQUIRED)

target_link_libraries(sparrow_platform
    PUBLIC
        Vulkan::Vulkan
    PRIVATE
        glfw
)

sparrow_enable_warnings(sparrow_platform)
```

- [ ] **Step 4: 验证 GREEN**

Run:

```powershell
cmake --preset windows-msvc --fresh
cmake --build --preset windows-msvc-debug --target sparrow_platform sparrow_build_system_smoke
ctest --preset windows-msvc-debug -R "^sparrow\.build-system-smoke$"
```

Expected:

- configure exit code 0。
- `sparrow_platform` 与 `sparrow_build_system_smoke` 构建成功。
- CTest 输出 `100% tests passed, 0 tests failed`。
- smoke test 不创建窗口和 Vulkan 设备。

- [ ] **Step 5: 标记 OpenSpec 任务 2.1 完成并提交**

将 `tasks.md` 中任务 `2.1` 改为 `[x]`。

```powershell
git add CMakeLists.txt Platform/CMakeLists.txt Tests/CMakeLists.txt Tests/BuildSystemSmoke.cpp openspec/changes/p1-01-establish-target-based-cmake/tasks.md
git commit -m "build: scope platform dependencies to its target"
```

Expected: commit 成功；Platform smoke test 保持通过。

### Task 3: 迁移 Core 和 Sandbox 的显式依赖

**Files:**
- Modify: `Tests/BuildSystemSmoke.cpp`
- Modify: `Tests/CMakeLists.txt`
- Modify: `Core/CMakeLists.txt`
- Modify: `Sample/SandBox/CMakeLists.txt`
- Modify: `openspec/changes/p1-01-establish-target-based-cmake/tasks.md`

- [ ] **Step 1: 扩展 smoke test 以消费 Core 公共接口**

将 `Tests/BuildSystemSmoke.cpp` 完整替换为：

```cpp
#include "Graphic/SpVKCommon.h"
#include "SpApplication.h"
#include "SpLog.h"

#include <type_traits>

static_assert(std::is_class_v<spe::SpApplication>);
static_assert(std::is_class_v<spe::SpLog>);
static_assert(VK_HEADER_VERSION > 0);

int main()
{
    return 0;
}
```

将 `Tests/CMakeLists.txt` 完整替换为：

```cmake
add_executable(sparrow_build_system_smoke
    BuildSystemSmoke.cpp
)

target_compile_features(sparrow_build_system_smoke PRIVATE cxx_std_17)
target_link_libraries(sparrow_build_system_smoke
    PRIVATE
        sparrow::core
        sparrow::platform
)
sparrow_enable_warnings(sparrow_build_system_smoke)

add_test(
    NAME sparrow.build-system-smoke
    COMMAND sparrow_build_system_smoke
)
set_tests_properties(sparrow.build-system-smoke PROPERTIES LABELS "unit;smoke")
```

- [ ] **Step 2: 验证 Core alias 缺失导致 RED**

Run:

```powershell
cmake --preset windows-msvc --fresh
```

Expected: FAIL，CMake 报告 `sparrow::core` target 不存在。

- [ ] **Step 3: 用 target 级依赖完整替换 Core 构建脚本**

将 `Core/CMakeLists.txt` 完整替换为：

```cmake
add_library(sparrow_core
    Private/SpApplication.cpp
)
add_library(sparrow::core ALIAS sparrow_core)

target_compile_features(sparrow_core PUBLIC cxx_std_17)
target_include_directories(sparrow_core
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/Public>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/Private"
)

sparrow_enable_warnings(sparrow_core)
```

Core 当前没有使用 Platform 类型，因此不保留原来的 `PUBLIC sparrow_platform` 隐式依赖。

- [ ] **Step 4: 让 Sandbox 显式链接真实依赖**

将 `Sample/SandBox/CMakeLists.txt` 完整替换为：

```cmake
add_executable(SandBox
    Main.cpp
)

target_compile_features(SandBox PRIVATE cxx_std_17)
target_link_libraries(SandBox
    PRIVATE
        sparrow::core
        sparrow::platform
)
sparrow_enable_warnings(SandBox)
```

- [ ] **Step 5: 验证 Core、Sandbox 和 smoke test GREEN**

Run:

```powershell
cmake --preset windows-msvc --fresh
cmake --build --preset windows-msvc-debug --target sparrow_core SandBox sparrow_build_system_smoke
ctest --preset windows-msvc-debug -R "^sparrow\.build-system-smoke$"
```

Expected:

- configure exit code 0。
- 三个 target 构建成功。
- smoke test 通过。
- `sparrow_core` 不需要链接 `sparrow_platform`，而 Sandbox 和 smoke test 显式链接两者。

- [ ] **Step 6: 标记 OpenSpec 任务 2.2 和 2.3 完成并提交**

将 `tasks.md` 中任务 `2.2`、`2.3` 改为 `[x]`。

```powershell
git add Core/CMakeLists.txt Sample/SandBox/CMakeLists.txt Tests/CMakeLists.txt Tests/BuildSystemSmoke.cpp openspec/changes/p1-01-establish-target-based-cmake/tasks.md
git commit -m "build: declare core and sandbox dependencies"
```

Expected: commit 成功；Debug 目标构建和 smoke test 仍通过。

### Task 4: 移除全局依赖并验证可选组件

**Files:**
- Create: `Tests/CMake/CheckNoGlobalBuildCommands.cmake`
- Modify: `Tests/CMakeLists.txt`
- Modify: `CMakeLists.txt`
- Modify: `openspec/changes/p1-01-establish-target-based-cmake/tasks.md`

- [ ] **Step 1: 写入禁止全局依赖命令的失败测试**

创建 `Tests/CMake/CheckNoGlobalBuildCommands.cmake`：

```cmake
if(NOT DEFINED SPARROW_SOURCE_DIR)
    message(FATAL_ERROR "SPARROW_SOURCE_DIR is required")
endif()

set(first_party_cmake_files
    "${SPARROW_SOURCE_DIR}/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Platform/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Core/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Editor/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Sample/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Sample/SandBox/CMakeLists.txt"
    "${SPARROW_SOURCE_DIR}/Tests/CMakeLists.txt"
)

# Match only directory-scoped commands at the start of a line, so target_*
# commands (target_include_directories, target_link_libraries, ...) do not
# trigger false positives from substring matching.
set(forbidden_command_pattern
    "^[ \t]*(include_directories|link_directories|link_libraries|add_definitions)[ \t]*\\("
)

foreach(cmake_file IN LISTS first_party_cmake_files)
    file(STRINGS "${cmake_file}" cmake_lines)
    foreach(cmake_line IN LISTS cmake_lines)
        string(REGEX MATCH "${forbidden_command_pattern}" forbidden_match "${cmake_line}")
        if(NOT forbidden_match STREQUAL "")
            message(FATAL_ERROR "${cmake_file} contains forbidden command: ${forbidden_match}")
        endif()
    endforeach()
endforeach()
```

Run:

```powershell
cmake -DSPARROW_SOURCE_DIR="$PWD" -P Tests/CMake/CheckNoGlobalBuildCommands.cmake
```

Expected: FAIL，明确指出根 `CMakeLists.txt` 仍包含 `include_directories(` 或 `add_definitions(`。

- [ ] **Step 2: 将根构建脚本替换为最终 target-based 版本**

将根 `CMakeLists.txt` 完整替换为：

```cmake
cmake_minimum_required(VERSION 3.26)

project(SparrowEngine LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(SparrowWarnings)
include(CTest)

option(SPARROW_BUILD_SAMPLES "Build SparrowEngine samples" ON)
option(SPARROW_BUILD_EDITOR "Build SparrowEngine editor" OFF)

set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

foreach(config_name IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
    string(TOUPPER "${config_name}" config_name_upper)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/bin/${config_name}")
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_${config_name_upper} "${CMAKE_BINARY_DIR}/lib/${config_name}")
endforeach()

add_subdirectory(Platform)
add_subdirectory(Core)

if(SPARROW_BUILD_EDITOR)
    add_subdirectory(Editor)
endif()

if(SPARROW_BUILD_SAMPLES)
    add_subdirectory(Sample)
endif()

if(BUILD_TESTING)
    add_subdirectory(Tests)
endif()
```

- [ ] **Step 3: 注册架构约束测试**

将 `Tests/CMakeLists.txt` 完整替换为：

```cmake
add_executable(sparrow_build_system_smoke
    BuildSystemSmoke.cpp
)

target_compile_features(sparrow_build_system_smoke PRIVATE cxx_std_17)
target_link_libraries(sparrow_build_system_smoke
    PRIVATE
        sparrow::core
        sparrow::platform
)
sparrow_enable_warnings(sparrow_build_system_smoke)

add_test(
    NAME sparrow.build-system-smoke
    COMMAND sparrow_build_system_smoke
)
set_tests_properties(sparrow.build-system-smoke PROPERTIES LABELS "unit;smoke")

add_test(
    NAME sparrow.no-global-build-commands
    COMMAND
        ${CMAKE_COMMAND}
        -DSPARROW_SOURCE_DIR=${PROJECT_SOURCE_DIR}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/CMake/CheckNoGlobalBuildCommands.cmake
)
set_tests_properties(sparrow.no-global-build-commands PROPERTIES LABELS "architecture;smoke")
```

- [ ] **Step 4: 验证全局依赖检查 GREEN**

Run:

```powershell
cmake -DSPARROW_SOURCE_DIR="$PWD" -P Tests/CMake/CheckNoGlobalBuildCommands.cmake
cmake --preset windows-msvc --fresh
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
```

Expected:

- CMake script exit code 0。
- configure 和 Debug build exit code 0。
- CTest 发现 `sparrow.build-system-smoke` 与 `sparrow.no-global-build-commands`。
- 输出 `100% tests passed, 0 tests failed`。

- [ ] **Step 5: 验证 Sample、Editor 和测试关闭配置**

Run:

```powershell
cmake --preset windows-msvc -B build/windows-options-off --fresh -DSPARROW_BUILD_SAMPLES=OFF -DSPARROW_BUILD_EDITOR=OFF -DBUILD_TESTING=OFF
cmake --build build/windows-options-off --config Debug
$unexpected = @(
    'build/windows-options-off/Sample',
    'build/windows-options-off/Editor',
    'build/windows-options-off/Tests'
) | Where-Object { Test-Path -LiteralPath $_ }
if ($unexpected.Count -ne 0) { throw "Disabled component directories exist: $unexpected" }
ctest --test-dir build/windows-options-off -C Debug -N
```

Expected:

- configure/build exit code 0。
- PowerShell 检查不抛出异常。
- CTest 输出 `Total Tests: 0`。

- [ ] **Step 6: 标记 OpenSpec 任务 1.1、3.1、3.2、2.3 完成并提交**

将 `tasks.md` 中任务 `1.1`、`3.1`、`3.2`、`2.3` 改为 `[x]`。

```powershell
git add CMakeLists.txt Tests/CMakeLists.txt Tests/CMake/CheckNoGlobalBuildCommands.cmake openspec/changes/p1-01-establish-target-based-cmake/tasks.md
git commit -m "test: enforce target-based CMake contracts"
```

Expected: commit 成功；两个 CTest 测试保持通过。

### Task 5: 完成 Debug、Release 和依赖诊断验证

**Files:**
- Modify: `openspec/changes/p1-01-establish-target-based-cmake/tasks.md`

- [ ] **Step 1: 运行全新 Debug 配置、构建和测试**

Run:

```powershell
cmake --preset windows-msvc --fresh
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug
```

Expected: 三条命令 exit code 0，CTest 输出 `100% tests passed, 0 tests failed`。

- [ ] **Step 2: 运行 Release 构建和测试**

Run:

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```

Expected: 两条命令 exit code 0，Release CTest 输出 `100% tests passed, 0 tests failed`。

- [ ] **Step 3: 验证 Debug 与 Release 产物隔离**

Run:

```powershell
$requiredArtifacts = @(
    'build/windows-msvc/bin/Debug/SandBox.exe',
    'build/windows-msvc/bin/Release/SandBox.exe',
    'build/windows-msvc/bin/Debug/sparrow_build_system_smoke.exe',
    'build/windows-msvc/bin/Release/sparrow_build_system_smoke.exe',
    'build/windows-msvc/lib/Debug/sparrow_platform.lib',
    'build/windows-msvc/lib/Release/sparrow_platform.lib',
    'build/windows-msvc/lib/Debug/sparrow_core.lib',
    'build/windows-msvc/lib/Release/sparrow_core.lib'
)
$missingArtifacts = $requiredArtifacts | Where-Object { -not (Test-Path -LiteralPath $_) }
if ($missingArtifacts.Count -ne 0) { throw "Missing build artifacts: $missingArtifacts" }
```

Expected: PowerShell 检查 exit code 0，没有缺失产物。

- [ ] **Step 4: 验证 Vulkan 缺失时配置明确失败**

Run:

```powershell
cmake -S . -B build/windows-missing-vulkan -G "Visual Studio 17 2022" -A x64 -DSPARROW_BUILD_SAMPLES=OFF -DSPARROW_BUILD_EDITOR=OFF -DBUILD_TESTING=OFF -DCMAKE_DISABLE_FIND_PACKAGE_Vulkan=TRUE
```

Expected: FAIL，输出明确包含 `Vulkan`、`REQUIRED` 或 `CMAKE_DISABLE_FIND_PACKAGE_Vulkan`，证明失败来自必需 Vulkan 依赖而不是语法错误。

- [ ] **Step 5: 运行架构与 OpenSpec 完整验证**

Run:

```powershell
cmake -DSPARROW_SOURCE_DIR="$PWD" -P Tests/CMake/CheckNoGlobalBuildCommands.cmake
openspec.cmd validate "p1-01-establish-target-based-cmake" --type change --strict --json --no-interactive
```

Expected:

- 架构检查 exit code 0。
- OpenSpec JSON 中 `valid` 为 `true`，`issues` 为空。

- [ ] **Step 6: 标记最终 OpenSpec 任务并提交验证证据状态**

将 `tasks.md` 中任务 `4.1` 改为 `[x]`。确认所有 8 个 tracked task 都为 `[x]` 后运行：

```powershell
openspec.cmd instructions apply --change "p1-01-establish-target-based-cmake" --json
git add openspec/changes/p1-01-establish-target-based-cmake/tasks.md
git commit -m "docs: complete target-based build tasks"
```

Expected:

- apply instructions 返回 `state: "all_done"`。
- progress 显示 8/8 complete、0 remaining。
- commit 成功。

## 需求追踪

| OpenSpec Requirement | 实施任务 | 验证 |
|---|---|---|
| 标准 Windows 构建入口 | Task 1、Task 5 | configure/build/test presets |
| 显式 Target 依赖 | Task 2、Task 3、Task 4 | 编译 smoke test、禁止全局命令测试 |
| 稳定 Target 命名 | Task 2、Task 3 | `sparrow::platform`、`sparrow::core` consumer build |
| 可选组件配置 | Task 1、Task 4 | 独立 options-off 构建树 |
| CTest 集成 | Task 2、Task 3、Task 4 | Debug/Release CTest |
| 可预测的构建产物 | Task 1、Task 5 | Debug/Release 文件存在性检查 |
| 缺失依赖诊断 | Task 2、Task 5 | 禁用 Vulkan package 的失败配置 |

## 完成后的下一步

实现完成后不要直接归档。先运行 `openspec-verify-change p1-01-establish-target-based-cmake`，处理所有 CRITICAL 和 WARNING，再使用 `openspec-archive-change p1-01-establish-target-based-cmake` 同步主规范并归档。
