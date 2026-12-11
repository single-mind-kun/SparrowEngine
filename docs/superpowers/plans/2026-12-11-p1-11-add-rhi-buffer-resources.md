# P1.C11 RHI Buffer Resources Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 为 Fake/Vulkan RHI 提供经校验的拥有型 Buffer、host-visible 数据上传和一致错误语义。

**Architecture:** 公共层统一校验 BufferDesc/范围；Fake 保存 byte vector；Vulkan 每 Buffer 单独分配 HostVisible memory，非 coherent 上传按 atom size flush。MVP 不引入 VMA 或 staging queue。

**Tech Stack:** C++17、Vulkan Buffer/DeviceMemory、RHI contract tests、CMake/CTest。

---

## 文件结构

- 前置：P1.C09 已验证归档。
- 创建：RHI `Buffer.h`、`BufferValidation.cpp`；Fake buffer；Vulkan `VulkanBuffer.h/.cpp`、`MemoryTypeSelector.h/.cpp`。
- 创建：`Tests/RHI/BufferContractTests.cpp`、Vulkan selector/upload/lifecycle tests、`VulkanBufferSmoke.cpp`。
- 修改：Device/CommandList/CMake/`tasks.md`。

### Task 1: BufferDesc 与统一校验

**Files:** Create RHI buffer/validation and contract tests.

- [ ] **Step 1: 写有效/无效描述测试**

```cpp
SP_TEST(buffer_desc_rejects_zero_size) {
    auto r=ValidateBufferDesc({0,BufferUsage::Vertex,MemoryAccess::CpuToGpu});
    SP_CHECK(!r && r.ErrorValue().code==ErrorCode::InvalidArgument);
}
SP_TEST(buffer_desc_accepts_mvp_vertex_buffer) {
    SP_CHECK(ValidateBufferDesc({60,BufferUsage::Vertex,MemoryAccess::CpuToGpu}));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.buffer-contract`
Expected: FAIL，Buffer API 不存在。

- [ ] **Step 3: 写最小 API**

定义 bitmask `BufferUsage { Vertex, CopySrc, CopyDst }`、`MemoryAccess { CpuToGpu }`、`BufferDesc{uint64_t size; BufferUsage usage; MemoryAccess access}` 和不可复制 `IBuffer`（Size/Usage/Upload）；Device::CreateBuffer 在 Backend 前调用 Validate。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.buffer-contract`
Expected: 零尺寸、空 usage、未知组合和有效 Vertex 用例通过。

- [ ] **Step 5: 更新 1.1 并提交**

```powershell
git add Core/RHI Tests/RHI openspec/changes/p1-11-add-rhi-buffer-resources/tasks.md
git commit -m "feat: define validated rhi buffers"
```

### Task 2: Fake Buffer 与原子越界行为

**Files:** Create Fake buffer; Extend shared contract tests.

- [ ] **Step 1: 写上传/越界/销毁后测试**

```cpp
SP_TEST(fake_buffer_upload_is_all_or_nothing) {
    auto b=FakeDevice().CreateBuffer({4,BufferUsage::Vertex,MemoryAccess::CpuToGpu}).Value();
    const std::byte initial[]{std::byte{1},std::byte{2}}; SP_CHECK(b->Upload(1,initial));
    auto before=b->Bytes(); const std::byte tooLarge[]{std::byte{9},std::byte{9},std::byte{9},std::byte{9}};
    SP_CHECK(!b->Upload(2,tooLarge) && b->Bytes()==before);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.buffer-contract`
Expected: FAIL，Fake Upload 不存在。

- [ ] **Step 3: 写最小 Fake**

构造时分配 `vector<byte>(size)`；Upload 先用 `offset > size || bytes.size() > size-offset` 做溢出安全判断，再一次 copy；destroy 清除 live id，后续访问返回 `InvalidHandle`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.buffer-contract`
Expected: 成功字节、越界零写入和销毁后错误通过。

- [ ] **Step 5: 更新 1.2 并提交**

```powershell
git add Tests/Fakes/RHI Tests/RHI openspec/changes/p1-11-add-rhi-buffer-resources/tasks.md
git commit -m "test: implement fake rhi buffers"
```

### Task 3: Memory type 选择与 VkBuffer 创建

**Files:** Create selector/Vulkan buffer and tests.

- [ ] **Step 1: 写 memory bits/property 测试**

```cpp
SP_TEST(memory_selector_requires_bits_and_host_visible) {
    auto types=Types({DeviceLocal(), HostVisible(), HostVisibleCoherent()});
    SP_CHECK(SelectMemoryType(0b110,types,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT).Value()==2);
    SP_CHECK(!SelectMemoryType(0b001,types,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.buffer-memory-selection`
Expected: FAIL，selector 不存在。

- [ ] **Step 3: 写最小创建实现**

VkBuffer usage 由 RHI flags 映射；查询 requirements 后选择 `(typeBits & 1<<i)` 且 HostVisible 的第一个类型，优先同时 HostCoherent；失败返回 `NoCompatibleMemoryType`，成功 allocate→bind，任一步失败逆序清理。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R "vulkan.buffer-(memory-selection|lifecycle)"`
Expected: 选择、VkResult 错误和部分失败清理通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Foundation Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-11-add-rhi-buffer-resources/tasks.md
git commit -m "feat: allocate vulkan buffer memory"
```

### Task 4: Upload 与 non-coherent flush

**Files:** Modify Vulkan buffer; Create upload tests.

- [ ] **Step 1: 写 flush 对齐测试**

```cpp
SP_TEST(non_coherent_upload_flushes_atom_aligned_range) {
    FakeBufferApi api; api.atomSize=256; auto b=MakeBuffer(api,1024,false);
    std::array<std::byte,20> bytes{}; SP_CHECK(b.Upload(300,bytes));
    SP_CHECK(api.flushOffset==256 && api.flushSize==256);
}
SP_TEST(out_of_range_upload_never_maps) { FakeBufferApi api; auto b=MakeBuffer(api,4,true); std::array<std::byte,5> x{}; SP_CHECK(!b.Upload(0,x) && api.mapCalls==0); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R vulkan.buffer-upload`
Expected: FAIL，Upload/flush 未实现。

- [ ] **Step 3: 写最小实现**

先统一范围校验；map 所需范围、memcpy、若非 coherent 则 floor(offset/atom)*atom 与 ceil(end/atom)*atom（clamp allocation）构造 flush range，最后 unmap；任一失败保留上下文且不做部分第二次写入。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R vulkan.buffer-upload`
Expected: coherent 无 flush、non-coherent 对齐、越界不 map 通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Core/Backends/Vulkan Tests/Backends/Vulkan openspec/changes/p1-11-add-rhi-buffer-resources/tasks.md
git commit -m "feat: upload host-visible vulkan buffers"
```

### Task 5: 生命周期、统一契约与门禁

**Files:** Modify command reference/lifecycle tests; Create smoke; Modify `tasks.md`.

- [ ] **Step 1: 写 ResourceInUse 与销毁顺序测试**

```cpp
SP_TEST(buffer_cannot_die_while_referenced_by_pending_command) { auto x=PendingBufferUse(); SP_CHECK(x.buffer.Reset().ErrorValue().code==ErrorCode::ResourceInUse); }
SP_TEST(vulkan_buffer_destroys_handle_before_memory) { FakeBufferApi api; { auto b=MakeBuffer(api,8,true); } SP_CHECK(api.events==Strings({"DestroyBuffer","FreeMemory"})); }
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.buffer-lifecycle`
Expected: FAIL，引用计数/顺序未保护。

- [ ] **Step 3: 写最小保护并参数化契约**

Command List 记录引用 owner id，Pending 前不可释放；完成后解除。将描述/上传/越界用例作为 factory 参数对 Fake 与 Vulkan smoke 执行相同断言。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -R "(rhi.buffer|vulkan.buffer)"; ctest --preset windows-msvc-debug -L gpu; cmake --build --preset windows-msvc-release; openspec.cmd validate p1-11-add-rhi-buffer-resources --type change --strict --json --no-interactive`
Expected: 契约错误类别一致，GPU Validation=0，Release/strict 通过。

- [ ] **Step 5: 更新 2.3/3.1 并提交**

```powershell
git add Core Tests openspec/changes/p1-11-add-rhi-buffer-resources/tasks.md
git commit -m "test: enforce rhi buffer contract"
```

## 完成门禁

Requirement 映射：描述校验→Task 1；上传→Task 2/4；生命周期→Task 5；Fake/Vulkan 一致→Task 5。OpenSpec verify 通过后归档。
