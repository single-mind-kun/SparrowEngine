# P1.C12 RHI Graphics Pipeline Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 定义并实现 MVP Shader Module、Graphics Pipeline 和 dynamic-rendering 绘制命令。

**Architecture:** 公共层校验 stage、vertex layout 和 pipeline 描述；Fake 记录命令；Vulkan 使用空 Pipeline Layout 与 Vulkan 1.3 dynamic rendering。MVP 仅一个 color target、无 descriptor/depth/blend。

**Tech Stack:** C++17、SPIR-V、Vulkan 1.3 Dynamic Rendering、RHI/Fake、CMake/CTest。

---

## 文件结构

- 前置：P1.C10、P1.C11 已验证归档。
- 创建：RHI `ShaderModule.h`、`GraphicsPipeline.h`、`RenderingCommands.h`；Fake shader/pipeline commands；Vulkan shader/pipeline implementation。
- 创建：RHI shader/pipeline/command contract tests，Vulkan pipeline tests 和 smoke。
- 修改：Device/CommandList/CMake/`tasks.md`。

### Task 1: ShaderModuleDesc 校验

**Files:** Create RHI shader header/tests.

- [ ] **Step 1: 写空、未对齐和 stage 测试**

```cpp
SP_TEST(shader_code_must_be_nonempty_and_word_aligned) {
    SP_CHECK(!ValidateShader({ShaderStage::Vertex,{}}));
    std::array<std::byte,3> bad{}; SP_CHECK(!ValidateShader({ShaderStage::Vertex,bad}));
}
SP_TEST(mvp_accepts_vertex_and_fragment_only) { SP_CHECK(!ValidateShader({ShaderStage::Compute,ValidSpirv()})); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.shader-module`
Expected: FAIL，Shader API 不存在。

- [ ] **Step 3: 写最小 API/校验**

定义 `ShaderStage { Vertex, Fragment, Compute }`、`ShaderModuleDesc{stage, span<const byte> code}`、不可复制 `IShaderModule`；本 change 只接受 Vertex/Fragment，校验 size>0、size%4==0、SPIR-V magic `0x07230203`，失败统一 `InvalidShaderCode`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.shader-module`
Expected: 所有输入校验通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Core/RHI Tests/RHI openspec/changes/p1-12-add-rhi-graphics-pipeline/tasks.md
git commit -m "feat: define rhi shader modules"
```

### Task 2: Fake/Vulkan Shader Module RAII

**Files:** Create Fake/Vulkan implementation and tests.

- [ ] **Step 1: 写输入生命周期测试**

```cpp
SP_TEST(shader_module_owns_code_after_creation) {
    auto code=ValidSpirvVector(); auto shader=Device().CreateShaderModule({ShaderStage::Vertex,code}).Value();
    code.clear(); SP_CHECK(shader->IsValid());
}
SP_TEST(vulkan_shader_is_destroyed_once) { FakeShaderApi api; { auto s=MakeShader(api); } SP_CHECK(api.destroyCalls==1); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R "(rhi|vulkan).shader-module"`
Expected: FAIL，实现不存在。

- [ ] **Step 3: 写最小实现**

Fake 复制 bytes；Vulkan 将 bytes 复制/转换为 `uint32_t` vector 后调用 `vkCreateShaderModule`，创建完成不保存调用方 span；析构单次 destroy，错误带 `vkCreateShaderModule` 上下文。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R "(rhi|vulkan).shader-module"`
Expected: Fake/Vulkan 生命周期用例通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Core Tests openspec/changes/p1-12-add-rhi-graphics-pipeline/tasks.md
git commit -m "feat: implement shader modules"
```

### Task 3: GraphicsPipelineDesc 校验

**Files:** Create pipeline header/tests.

- [ ] **Step 1: 写缺失 stage 与重复 location 测试**

```cpp
SP_TEST(mvp_pipeline_requires_both_stages) { auto d=ValidPipelineDesc(); d.fragment=nullptr; SP_CHECK(FailsInvalidPipeline(Validate(d))); }
SP_TEST(vertex_locations_are_unique) { auto d=ValidPipelineDesc(); d.attributes[1].location=d.attributes[0].location; SP_CHECK(FailsInvalidPipeline(Validate(d))); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.graphics-pipeline`
Expected: FAIL，pipeline 描述不存在。

- [ ] **Step 3: 写最小描述**

定义 `VertexFormat { Float2, Float3 }`、binding/attribute、`PrimitiveTopology::TriangleList`、`CullMode::None`、动态 viewport/scissor、`ColorFormat`；校验两个 stage、唯一 location、binding 存在、offset+formatSize<=stride、非 Unknown color format。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.graphics-pipeline`
Expected: 有效 MVP 与所有无效组合通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/RHI Tests/RHI openspec/changes/p1-12-add-rhi-graphics-pipeline/tasks.md
git commit -m "feat: define graphics pipeline contract"
```

### Task 4: Vulkan dynamic-rendering Pipeline

**Files:** Create Vulkan pipeline files/tests.

- [ ] **Step 1: 写创建结构测试**

```cpp
SP_TEST(vulkan_pipeline_uses_dynamic_rendering_color_format) {
    FakePipelineApi api; auto p=CreateMvpPipeline(api,ColorFormat::Bgra8Srgb);
    SP_CHECK(p && api.renderingInfo.colorAttachmentFormat==VK_FORMAT_B8G8R8A8_SRGB);
    SP_CHECK(api.dynamicStates==States({VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.graphics-pipeline`
Expected: FAIL，native pipeline 不存在。

- [ ] **Step 3: 写最小实现**

创建空 `VkPipelineLayout`；构造两个 shader stages、vertex input、triangle list、viewport/scissor dynamic、fill/no-cull、单 sample、单 color attachment；通过 `VkPipelineRenderingCreateInfo` 传最终 swapchain format；失败逆序销毁 layout。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.graphics-pipeline`
Expected: format 映射、参数、失败清理和 Pipeline→Layout 销毁顺序通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-12-add-rhi-graphics-pipeline/tasks.md
git commit -m "feat: create dynamic rendering pipeline"
```

### Task 5: Rendering/Bind/Draw 命令

**Files:** Create rendering command header; Modify Fake/Vulkan command list; Create contract tests.

- [ ] **Step 1: 写 Fake 顺序和 owner 失败测试**

```cpp
SP_TEST(draw_commands_record_in_order) {
    auto c=RecordingList(); c.BeginRendering(Target()); c.BindPipeline(Pipeline()); c.BindVertexBuffer(0,Buffer(),0); c.Draw(3,1,0,0); c.EndRendering();
    SP_CHECK(c.Events()==Strings({"BeginRendering","BindPipeline","BindVertexBuffer","Draw:3:1","EndRendering"}));
}
SP_TEST(binding_foreign_pipeline_fails) { SP_CHECK(FailsInvalidHandle(DeviceAList().BindPipeline(DeviceBPipeline()))); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.rendering-commands`
Expected: FAIL，命令未定义。

- [ ] **Step 3: 写最小实现**

仅 Recording 状态允许；BeginRendering 传 color view/clear/extent，Vulkan 调 `vkCmdBeginRendering`，bind 调对应 vkCmd，Draw 调 `vkCmdDraw`，End 调 `vkCmdEndRendering`；跟踪 insideRendering，禁止嵌套/外部 Draw。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.rendering-commands`
Expected: 顺序、状态、owner 和销毁对象用例通过。

- [ ] **Step 5: 更新 2.3 并提交**

```powershell
git add Core Tests openspec/changes/p1-12-add-rhi-graphics-pipeline/tasks.md
git commit -m "feat: record rhi graphics draw commands"
```

### Task 6: MVP Pipeline 集成与门禁

**Files:** Create pipeline smoke; Modify CMake/`tasks.md`.

- [ ] **Step 1: 写 GPU smoke**

从 runtime asset 读取两个 SPIR-V，创建 shader/buffer/pipeline，记录一次 BeginRendering/bind/draw/end 到 command list（不要求 Present），提交并等 Fence；Validation error 非零失败。

- [ ] **Step 2: 验证接线前 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.pipeline-smoke`
Expected: FAIL 或未注册。

- [ ] **Step 3: 注册 `integration;gpu;smoke`**

测试依赖 `sparrow_shaders`，工作目录为 target runtime dir，timeout 30。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; ctest --preset windows-msvc-debug -R vulkan.pipeline-smoke; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-12-add-rhi-graphics-pipeline --type change --strict --json --no-interactive`
Expected: Fake/Vulkan、Validation、Release 和 strict 通过。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add Core Tests openspec/changes/p1-12-add-rhi-graphics-pipeline/tasks.md
git commit -m "test: verify mvp graphics pipeline"
```

## 完成门禁

Requirement 映射：Shader Module→Task 1/2；描述→Task 3/4；绑定→Task 5；生命周期→Task 2/4/6。OpenSpec verify 通过后归档。
