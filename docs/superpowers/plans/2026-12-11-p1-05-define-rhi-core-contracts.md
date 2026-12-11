# P1.C05 RHI Core Contracts Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 建立图形 API 无关的 RHI target、最小对象所有权/能力/工厂契约和 CPU-only Fake Backend。

**Architecture:** RHI Public 只依赖 Foundation；Backend 通过编译期注册表创建。对象不可复制，公开强类型 Handle；Fake Backend 记录对象图和调用事件并支持故障注入。

**Tech Stack:** C++17、CMake/CTest、Foundation Result、Fake Backend、OpenSpec。

---

## 文件结构

- 前置：P1.C02 已验证归档；执行前创建 Superpowers worktree。
- 创建：`Core/RHI/CMakeLists.txt`、`Core/RHI/Public/Sparrow/RHI/{Types,Handle,Capabilities,Backend,BackendRegistry,Device,Queue}.h`、`Core/RHI/Private/BackendRegistry.cpp`。
- 创建：`Tests/Fakes/RHI/{FakeBackend,FakeDevice}.h/.cpp`、`Tests/RHI/{PublicHeaders,Handle,BackendRegistry,Capabilities,FakeBackend}Tests.cpp`。
- 修改：根/Tests CMake、当前 `tasks.md`。

### Task 1: RHI target 与无 Backend 公共头

**Files:** Create RHI CMake/public headers and `PublicHeadersTests.cpp`; Modify root/Tests CMake.

- [ ] **Step 1: 写 header consumer**

```cpp
#include <Sparrow/RHI/Backend.h>
#include <Sparrow/RHI/Device.h>
static_assert(!std::is_copy_constructible_v<sparrow::rhi::IDevice>);
int main() { return 0; }
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --preset windows-msvc --fresh`
Expected: FAIL，`sparrow::rhi` target/headers 不存在。

- [ ] **Step 3: 写最小 target/API**

声明 `GraphicsBackend { Fake, Vulkan, D3D12, Metal }`、`BackendCreateDesc{GraphicsBackend backend; bool enableValidation}`，以及不可复制的 `IBackend/IDevice/IQueue` 虚析构接口；RHI target 仅 PUBLIC 链接 Foundation。

- [ ] **Step 4: 验证 GREEN 与扫描**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_rhi_public_headers; rg -n "vulkan|Vk[A-Z]|GLFW|D3D12|Metal" Core/RHI/Public`
Expected: consumer 通过，扫描无匹配。

- [ ] **Step 5: 提交**

```powershell
git add CMakeLists.txt Core/RHI Tests
git commit -m "feat: establish backend-neutral rhi target"
```

### Task 2: 强类型 Handle 和所有权规则

**Files:** Create `Handle.h`, `HandleTests.cpp`; Modify core interfaces.

- [ ] **Step 1: 写移动/无效句柄失败测试**

```cpp
struct BufferTag;
SP_TEST(handle_tracks_invalid_value) {
    sparrow::rhi::Handle<BufferTag> h{7}; SP_CHECK(h.IsValid());
    auto moved = std::move(h); SP_CHECK(moved.IsValid() && !h.IsValid());
}
SP_TEST(device_rejects_invalid_child_handle) {
    FakeDevice d; auto r = d.Validate(Handle<BufferTag>{});
    SP_CHECK(!r && r.ErrorValue().code == ErrorCode::InvalidArgument);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.handle`
Expected: FAIL，Handle 不存在。

- [ ] **Step 3: 写最小实现**

`template<class Tag> class Handle` 保存 `uint64_t value_`，0 无效；禁复制、可移动，移动后源清零；比较只比较值。Device 子对象保存 owner id，跨 owner 或 0 返回 `InvalidHandle`（在 ErrorCode 增加该值）。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.handle`
Expected: 生命周期与无效句柄用例通过。

- [ ] **Step 5: 更新 1.1/1.2 并提交**

```powershell
git add Foundation Core/RHI Tests/RHI openspec/changes/p1-05-define-rhi-core-contracts/tasks.md
git commit -m "feat: define rhi ownership and handles"
```

### Task 3: Backend 注册与创建

**Files:** Create `BackendRegistry.h/.cpp`, `BackendRegistryTests.cpp`.

- [ ] **Step 1: 写未注册与已注册测试**

```cpp
SP_TEST(unregistered_backend_is_unsupported) {
    BackendRegistry r; auto result = r.Create({GraphicsBackend::Vulkan,false});
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::UnsupportedBackend);
}
SP_TEST(registered_backend_returns_unique_owner) {
    BackendRegistry r; r.Register(GraphicsBackend::Fake, &CreateFakeBackend);
    auto result = r.Create({GraphicsBackend::Fake,false}); SP_CHECK(result);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.backend-registry`
Expected: FAIL，注册表不存在。

- [ ] **Step 3: 写最小实现**

在 Foundation `ErrorCode` 增加 `UnsupportedBackend` 和 `InvalidHandle`。`BackendFactory = Result<std::unique_ptr<IBackend>>(*)(const BackendCreateDesc&)`；注册表用固定 `std::array` 按 enum 索引存函数，重复注册返回 `InvalidState`，未注册返回 `UnsupportedBackend`，工厂失败不保留部分对象。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.backend-registry`
Expected: 注册、重复注册、未注册和失败传播均通过。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Core/RHI Tests/RHI Foundation openspec/changes/p1-05-define-rhi-core-contracts/tasks.md
git commit -m "feat: add rhi backend registry"
```

### Task 4: Adapter/Device capability

**Files:** Create `Capabilities.h`, `CapabilitiesTests.cpp`; Modify Backend/Device interfaces.

- [ ] **Step 1: 写稳定 capability 测试**

```cpp
SP_TEST(fake_adapter_reports_configured_capabilities) {
    FakeBackendConfig config; config.adapterName="Fake GPU"; config.dynamicRendering=true;
    FakeBackend backend(config);
    auto adapters = backend.EnumerateAdapters();
    SP_CHECK(adapters.size()==1 && adapters[0].name=="Fake GPU");
    SP_CHECK(adapters[0].capabilities.dynamicRendering);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.capabilities`
Expected: FAIL，capability 类型/查询不存在。

- [ ] **Step 3: 写最小实现**

定义 `AdapterId`、`AdapterInfo{name,backend,deviceType,capabilities}`、`DeviceCapabilities{dynamicRendering,swapchain}`；`IBackend::EnumerateAdapters()` 返回稳定 vector，`CreateDevice(AdapterId)` 对未知 id 返回 `NotFound`。

- [ ] **Step 4: 验证 GREEN**

Run: `ctest --preset windows-msvc-debug -R rhi.capabilities`
Expected: 字段、稳定顺序和错误传播通过。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Core/RHI Tests/RHI openspec/changes/p1-05-define-rhi-core-contracts/tasks.md
git commit -m "feat: expose minimal rhi capabilities"
```

### Task 5: Fake Backend 对象图和故障注入

**Files:** Create `FakeBackend.h/.cpp`, `FakeDevice.h/.cpp`, `FakeBackendTests.cpp`.

- [ ] **Step 1: 写调用顺序/故障测试**

```cpp
SP_TEST(fake_backend_records_lifecycle) {
    FakeBackend b; { auto d=b.CreateDevice(b.DefaultAdapter()); SP_CHECK(d); }
    SP_CHECK(b.Events()==Events({"CreateDevice","DestroyDevice"}));
}
SP_TEST(fake_backend_injects_failure_without_partial_object) {
    FakeBackend b; b.FailNext(FakeOperation::CreateDevice, ErrorCode::BackendFailure);
    auto d=b.CreateDevice(b.DefaultAdapter()); SP_CHECK(!d && b.LiveObjectCount()==0);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R rhi.fake-backend`
Expected: FAIL，Fake 行为尚未实现。

- [ ] **Step 3: 写最小 Fake**

Fake state 持有 monotonic object id、`vector<FakeEvent>`、live id set 和 `map<FakeOperation,Error>`；每个 Create 先消费 failure，再分配 id/记录；拥有对象析构时记录一次并移除 id。

- [ ] **Step 4: 验证 GREEN 和无 GPU 性**

Run: `ctest --preset windows-msvc-debug -R rhi.fake-backend; ctest --preset windows-msvc-debug -L unit`
Expected: Fake/全部 CPU 测试通过，不加载 Vulkan/窗口。

- [ ] **Step 5: 更新 3.1 并提交**

```powershell
git add Tests/Fakes Tests/RHI openspec/changes/p1-05-define-rhi-core-contracts/tasks.md
git commit -m "test: add configurable fake rhi backend"
```

### Task 6: 完整边界验证

**Files:** Modify architecture tests and `tasks.md` only.

- [ ] **Step 1: 添加禁止标识扫描测试**

脚本扫描 `Core/RHI/Public`，模式固定为 `#include.*vulkan|\bVk[A-Z]|GLFW|ID3D12|Metal`，任何匹配 `FATAL_ERROR`。

- [ ] **Step 2: 运行扫描确认当前树 GREEN**

Run: `ctest --preset windows-msvc-debug -L architecture`
Expected: RHI public boundary 通过。

- [ ] **Step 3: 运行 Debug/Release 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; cmake --build --preset windows-msvc-release; ctest --preset windows-msvc-release -L unit`
Expected: 三条命令全部成功。

- [ ] **Step 4: OpenSpec strict validation**

Run: `openspec.cmd validate p1-05-define-rhi-core-contracts --type change --strict --json --no-interactive`
Expected: `valid: true` 且 issues 为空。

- [ ] **Step 5: 更新 3.2 并提交**

```powershell
git add Tests openspec/changes/p1-05-define-rhi-core-contracts/tasks.md
git commit -m "test: enforce rhi public boundary"
```

## 完成门禁

Requirement 映射：工厂→Task 3；所有权→Task 2；能力→Task 4；Fake→Task 5；类型隔离→Task 1/6。执行 OpenSpec verify 后再归档。
