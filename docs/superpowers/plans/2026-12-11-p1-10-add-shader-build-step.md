# P1.C10 Shader Build Pipeline Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 使用 Vulkan SDK 的 `glslc` 将 MVP GLSL 可复现、增量地编译为运行时可定位的 SPIR-V。

**Architecture:** `cmake/SparrowShaders.cmake` 为每个输入声明一个 OUTPUT custom command，`sparrow_shaders` 聚合产物；staging 与每配置 runtime assets 分离。构建探针先失败再添加最小配置。

**Tech Stack:** CMake 3.26+、glslc、GLSL、SPIR-V 1.6、PowerShell、CTest。

---

## 文件结构

- 前置：P1.C01 已验证归档；执行前创建 Superpowers worktree。
- 创建：`cmake/SparrowShaders.cmake`、`Resource/Shaders/MvpTriangle.vert/.frag`、`Tests/Shaders/invalid.frag`、`Tests/CMake/{CheckShaderCompilerMissing,CheckShaderIncremental,CheckShaderFailure,CheckShaderLayout}.cmake`。
- 修改：根/Tests/Sandbox CMake、`tasks.md`。

### Task 1: Shader 输入与 stage 契约

**Files:** Create two shaders and invalid fixture; Create `CheckShaderSources.cmake`.

- [ ] **Step 1: 写源码契约失败检查**

脚本读取 vertex/fragment，要求 vertex 包含 `layout(location = 0) in vec2`、`location = 1 in vec3`，fragment 包含 `location = 0` color；缺失时 `FATAL_ERROR`。

- [ ] **Step 2: 验证 RED**

Run: `cmake -P Tests/CMake/CheckShaderSources.cmake`
Expected: FAIL，两个输入文件尚不存在。

- [ ] **Step 3: 写最小 GLSL**

```glsl
// MvpTriangle.vert
#version 450
layout(location=0) in vec2 inPosition;
layout(location=1) in vec3 inColor;
layout(location=0) out vec3 color;
void main(){ gl_Position=vec4(inPosition,0.0,1.0); color=inColor; }
```

```glsl
// MvpTriangle.frag
#version 450
layout(location=0) in vec3 color;
layout(location=0) out vec4 outColor;
void main(){ outColor=vec4(color,1.0); }
```

invalid fixture 固定在第 4 行缺少分号，供诊断测试使用。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake -P Tests/CMake/CheckShaderSources.cmake`
Expected: exit 0，stage/布局契约通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Resource/Shaders Tests/CMake Tests/Shaders openspec/changes/p1-10-add-shader-build-step/tasks.md
git commit -m "feat: add mvp triangle shader sources"
```

### Task 2: `glslc` 查找和缺失诊断

**Files:** Create `SparrowShaders.cmake`, missing compiler check; Modify root CMake.

- [ ] **Step 1: 写禁用编译器探针**

Run: `cmake -S . -B build/shader-missing -DSPARROW_GLSLC_EXECUTABLE=Z:/missing/glslc.exe`
Expected: 现状可能错误地成功；将其记录为 RED，期望明确失败。

- [ ] **Step 2: 添加失败断言脚本**

`CheckShaderCompilerMissing.cmake` 执行上述 configure，要求非零并且输出同时包含 `glslc` 与 `Vulkan SDK`，否则自身失败。

- [ ] **Step 3: 写最小查找函数**

`find_program(SPARROW_GLSLC_EXECUTABLE NAMES glslc HINTS "$ENV{VULKAN_SDK}/Bin" REQUIRED)`；若用户给定路径不存在，`message(FATAL_ERROR "glslc from Vulkan SDK was not found: ...")`。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake -P Tests/CMake/CheckShaderCompilerMissing.cmake; cmake --preset windows-msvc --fresh`
Expected: 缺失探针识别预期错误，正常 SDK 配置成功。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add CMakeLists.txt cmake Tests/CMake openspec/changes/p1-10-add-shader-build-step/tasks.md
git commit -m "build: require vulkan shader compiler"
```

### Task 3: 每 Shader 增量 custom command

**Files:** Modify helper/root CMake; Create incremental check.

- [ ] **Step 1: 写产物缺失 RED**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_shaders`
Expected: FAIL，target 尚不存在。

- [ ] **Step 2: 写增量断言**

脚本记录两个 `.spv` 的 LastWriteTime，立即二次构建要求时间不变；复制并修改 vertex fixture 后构建，要求仅 vertex 输出时间变化。

- [ ] **Step 3: 写最小 CMake helper**

`sparrow_compile_shader(SOURCE ... STAGE ... OUTPUT ...)` 使用 `add_custom_command(OUTPUT ... COMMAND glslc --target-env=vulkan1.3 --target-spv=spv1.6 -fshader-stage=<stage> -o <output> <source> DEPENDS <source> VERBATIM)`；两个 output 聚合为 `sparrow_shaders`。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_shaders; cmake -P Tests/CMake/CheckShaderIncremental.cmake`
Expected: 两个非空 SPIR-V 生成，无变化不重编译，单输入变化只重建对应输出。

- [ ] **Step 5: 更新 2.1/2.2（增量部分）并提交**

```powershell
git add CMakeLists.txt cmake Tests/CMake openspec/changes/p1-10-add-shader-build-step/tasks.md
git commit -m "build: compile shaders incrementally"
```

### Task 4: 编译失败诊断

**Files:** Create `CheckShaderFailure.cmake`; Modify helper if needed.

- [ ] **Step 1: 运行 invalid fixture**

Run: `glslc --target-env=vulkan1.3 -fshader-stage=frag Tests/Shaders/invalid.frag -o build/invalid.spv`
Expected: FAIL，输出文件名和第 4 行。

- [ ] **Step 2: 写自动断言脚本**

脚本执行同一命令，要求 exit 非零、输出匹配 `invalid.frag` 和 `:4`，并确认 `invalid.spv` 不存在。

- [ ] **Step 3: 统一构建诊断**

helper 的命令必须保留编译器 stdout/stderr，不用吞输出的包装器；stage 参数显式来自 `.vert/.frag` 映射，未知后缀配置失败。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake -P Tests/CMake/CheckShaderFailure.cmake`
Expected: 脚本通过，证明底层编译确实失败且诊断完整。

- [ ] **Step 5: 完成 2.2 并提交**

```powershell
git add cmake Tests/CMake Tests/Shaders openspec/changes/p1-10-add-shader-build-step/tasks.md
git commit -m "test: preserve shader compiler diagnostics"
```

### Task 5: Runtime assets 与完整门禁

**Files:** Modify helper/Sandbox CMake; Create layout check; Modify `tasks.md`.

- [ ] **Step 1: 写路径失败检查**

脚本要求 `build/windows-msvc/bin/Debug/assets/shaders/MvpTriangle.vert.spv` 和 fragment 产物存在且非空，并扫描二进制资源清单不得包含源码根绝对路径。

- [ ] **Step 2: 验证 RED**

Run: `cmake -DCONFIG=Debug -P Tests/CMake/CheckShaderLayout.cmake`
Expected: FAIL，runtime assets 尚未复制。

- [ ] **Step 3: 写最小布局**

为 Sandbox 添加 POST_BUILD copy_if_different，把 staging SPIR-V 放入 `$<TARGET_FILE_DIR:SparrowSandbox>/assets/shaders`；运行时常量只使用 `assets/shaders/<name>.spv`。

- [ ] **Step 4: 完整验证**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_shaders SparrowSandbox; cmake -DCONFIG=Debug -P Tests/CMake/CheckShaderLayout.cmake; cmake --build --preset windows-msvc-release; cmake -DCONFIG=Release -P Tests/CMake/CheckShaderLayout.cmake; openspec.cmd validate p1-10-add-shader-build-step --type change --strict --json --no-interactive`
Expected: 两配置路径/非空检查与 strict validation 通过。

- [ ] **Step 5: 更新 3.1/3.2 并提交**

```powershell
git add CMakeLists.txt cmake Resource Sample Tests openspec/changes/p1-10-add-shader-build-step/tasks.md
git commit -m "build: stage runtime shader assets"
```

## 完成门禁

Requirement 映射：编译→Task 1–3；增量→Task 3；诊断→Task 2/4；稳定路径→Task 5。OpenSpec verify 通过后归档。
