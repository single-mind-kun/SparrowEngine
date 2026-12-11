# P1.C14 MVP Triangle Rendering Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 仅通过 Platform、RHI、Renderer 公共接口在 Sandbox 中持续绘制 RGB 三角形并干净关闭。

**Architecture:** `TrianglePass` 是 Renderer Private 的最小 pass，初始化时加载 SPIR-V、创建 Vertex Buffer/Shader/Pipeline，帧内只编码命令。Sandbox 只承担 composition root，不包含 Vulkan 头、`Vk*` 或 Backend downcast。

**Tech Stack:** C++17、GLSL/SPIR-V、RHI/Fake/Vulkan、Dynamic Rendering、CMake/CTest。

---

## 文件结构

- 前置：P1.C12、P1.C13 已验证归档。
- 创建：`Core/Renderer/Private/Passes/TrianglePass.h/.cpp`、`Core/Renderer/Private/Passes/TriangleData.h`、`Tests/Renderer/{TriangleData,TrianglePassInit,TrianglePassDraw}Tests.cpp`、`Tests/Applications/MvpTriangleSmoke.cpp`。
- 修改：Sandbox Main/CMake、Renderer CMake、architecture scripts、`tasks.md`。

### Task 1: 顶点数据与 Shader 布局契约

**Files:** Create triangle data/test; Verify existing Shader inputs.

- [ ] **Step 1: 写布局失败测试**

```cpp
SP_TEST(triangle_vertices_match_pipeline_layout) {
    static_assert(sizeof(TriangleVertex)==sizeof(float)*5);
    auto v=MvpTriangleVertices(); SP_CHECK(v.size()==3);
    SP_CHECK(v[0].color!=v[1].color && v[1].color!=v[2].color);
    auto layout=TriangleVertexLayout();
    SP_CHECK(layout.attributes[0].location==0 && layout.attributes[0].format==VertexFormat::Float2);
    SP_CHECK(layout.attributes[1].location==1 && layout.attributes[1].format==VertexFormat::Float3);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.triangle-data`
Expected: FAIL，TriangleData 不存在。

- [ ] **Step 3: 写最小数据**

定义 `TriangleVertex{std::array<float,2> position; std::array<float,3> color}` 和三个 NDC 顶点 `(-0.5,0.5,red),(0.5,0.5,green),(0,-0.5,blue)`；layout stride=20、offset 0/8，triangle list，与 C10 Shader location 一致。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.triangle-data; cmake --build --preset windows-msvc-debug --target sparrow_shaders`
Expected: 布局测试和 Shader 构建通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-14-render-mvp-triangle/tasks.md
git commit -m "feat: define mvp triangle vertex data"
```

### Task 2: TrianglePass 初始化与失败清理

**Files:** Create pass and init tests; Modify Renderer CMake.

- [ ] **Step 1: 写初始化/每阶段失败测试**

```cpp
SP_TEST(triangle_pass_creates_resources_in_order) {
    FakeDevice d; auto p=TrianglePass::Create(d,Assets(),ColorFormat::Bgra8Srgb);
    SP_CHECK(p && d.Events()==Strings({"CreateVertexShader","CreateFragmentShader","CreateBuffer","UploadBuffer","CreatePipeline"}));
}
SP_TEST(triangle_pass_failure_releases_created_resources_reverse) {
    for (auto op : {VertexShaderOp,FragmentShaderOp,BufferOp,UploadOp,PipelineOp}) {
        FakeDevice d; d.FailNext(op); SP_CHECK(!TrianglePass::Create(d,Assets(),Bgra())); SP_CHECK(d.LiveObjectCount()==0);
    }
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.triangle-pass-init`
Expected: FAIL，pass 不存在。

- [ ] **Step 3: 写最小初始化**

`TrianglePass::Create(IDevice&, IAssetReader&, ColorFormat)` 依次读取两个相对路径、创建 Shader、host-visible Vertex Buffer、Upload、GraphicsPipeline；局部 unique owners 只在全部成功后 move 到 pass，任一 Result 错误加 `TrianglePass::<stage>` context。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.triangle-pass-init`
Expected: 正常顺序、五个失败点、缺失 Shader 路径均通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-14-render-mvp-triangle/tasks.md
git commit -m "feat: initialize triangle render pass"
```

### Task 3: 固定 Draw 命令序列

**Files:** Modify pass; Create draw tests.

- [ ] **Step 1: 写 Fake 命令序列测试**

```cpp
SP_TEST(triangle_pass_records_exact_draw_sequence) {
    auto pass=MakeFakeTrianglePass(); auto cmd=RecordingList();
    SP_CHECK(pass.Record(cmd,Target(800,600)));
    SP_CHECK(cmd.Events()==Strings({"BeginRendering:clear","SetViewport:800x600","SetScissor:800x600","BindPipeline","BindVertexBuffer:0","Draw:3:1","EndRendering"}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R renderer.triangle-pass-draw`
Expected: FAIL，Record 未实现。

- [ ] **Step 3: 写最小 Record**

目标包含 image view/extent；固定 clear color，动态 viewport/scissor 使用 extent；绑定唯一 pipeline/buffer 后 `Draw(3,1,0,0)`；任一步失败立即返回带命令名 context，不继续录制后续命令。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R renderer.triangle-pass-draw`
Expected: 成功顺序和各命令失败短路通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/Renderer Tests/Renderer openspec/changes/p1-14-render-mvp-triangle/tasks.md
git commit -m "feat: record triangle draw pass"
```

### Task 4: Sandbox composition root 与 Backend 隔离

**Files:** Modify `Sample/SandBox/Main.cpp`, CMake; Create architecture check.

- [ ] **Step 1: 写禁止 Backend 标识测试**

脚本扫描 `Sample/SandBox`，固定禁止 `#include.*vulkan`、`\bVk[A-Z]`、`SpVK`、`VulkanBackend`、`dynamic_cast`；当前源码应触发失败。

- [ ] **Step 2: 验证 RED**

Run: `cmake -P Tests/CMake/CheckApplicationBackendLeak.cmake`
Expected: FAIL，命中现有 Vulkan include/dynamic_cast。

- [ ] **Step 3: 最小重构 Main**

Main 顺序：初始化 diagnostics→注册 GLFW/Vulkan factories→公共 WindowFactory 创建窗口→BackendRegistry 以 `GraphicsBackend::Vulkan` 创建→枚举/创建设备/swapchain→创建 Renderer→调用 Renderer 公共 `InitializeMvpTriangle(assetReader)` 让其创建私有 TrianglePass→事件循环调用公共 `RenderFrame()`；只使用公共接口，错误记录后返回非零。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake -P Tests/CMake/CheckApplicationBackendLeak.cmake; cmake --build --preset windows-msvc-debug --target SparrowSandbox`
Expected: 扫描和编译通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Sample Tests/CMake openspec/changes/p1-14-render-mvp-triangle/tasks.md
git commit -m "refactor: compose sandbox through public rendering api"
```

### Task 5: 可见三角形 smoke 和关闭顺序

**Files:** Create/modify application smoke; Modify Sandbox args if required.

- [ ] **Step 1: 写固定 3 帧 smoke**

测试启动 Sandbox `--frames 3`（若参数尚未正式交付，C14 仅内部 test hook），要求 Fake telemetry 三帧各一次 Draw(3,1)，退出码 0；关闭事件断言 WaitIdle 先于 pass/device/window 销毁。

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R application.mvp-triangle-smoke --output-on-failure`
Expected: FAIL，应用尚未完成帧或固定退出。

- [ ] **Step 3: 写最小循环/关闭**

每轮 PollEvents/DrainEvents，窗口未关闭则渲染；达到 test frame limit 请求关闭。作用域/显式 Shutdown 保证停止循环→WaitIdle→pass→renderer/swapchain/device/backend→window。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -R "renderer.triangle|application.mvp-triangle-smoke"; ctest --preset windows-msvc-debug -L gpu; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-14-render-mvp-triangle --type change --strict --json --no-interactive`
Expected: Fake draw、真实窗口三角形运行、Validation=0、Release/strict 通过。

- [ ] **Step 5: 更新 3.1/3.2 并提交**

```powershell
git add Core/Renderer Sample Tests openspec/changes/p1-14-render-mvp-triangle/tasks.md
git commit -m "feat: render mvp triangle end to end"
```

## 完成门禁

Requirement 映射：可见三角形→Task 1/2/5；公共组装→Task 4；绘制顺序→Task 3；正常关闭→Task 5。OpenSpec verify 通过后归档。
