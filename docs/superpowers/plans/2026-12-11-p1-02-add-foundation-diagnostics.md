# P1.C02 Foundation Diagnostics Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 建立只依赖 STL 的 Foundation target，并提供结构化 Error/Result、后端无关日志和可验证的断言策略。

**Architecture:** `sparrow_foundation` 是最低层模块；Public API 只暴露 Sparrow 类型，spdlog 仅存在于 Private。测试使用仓库内最小 harness，所有行为按 RED → GREEN → REFACTOR 实施。

**Tech Stack:** C++17、CMake 3.26+、CTest、spdlog（Private）、MSVC Debug/Release、OpenSpec。

---

## 执行约束与文件结构

- 前置：`p1-01-establish-target-based-cmake` 已完成并归档；执行时先使用 `superpowers:using-git-worktrees`。
- 创建：`Foundation/CMakeLists.txt`、`Foundation/Public/Sparrow/Foundation/{Error,Result,SourceLocation,Log,Assert}.h`、`Foundation/Private/Log.cpp`。
- 创建：`Tests/TestSupport/{TestHarness.h,TestMain.cpp}`、`Tests/Foundation/{ResultTests,LogTests,AssertReleaseTests}.cpp`、`Tests/Foundation/AssertDeathProbe.cpp`。
- 修改：根 `CMakeLists.txt`、`Tests/CMakeLists.txt`、`Platform/Public/SpLog.h`、`Platform/Private/SpLog.cpp`、当前 change 的 `tasks.md`。

### Task 1: 建立 Foundation target 与测试 harness

**Files:** Create `Foundation/CMakeLists.txt`, `Tests/TestSupport/TestHarness.h`, `Tests/TestSupport/TestMain.cpp`; Modify `CMakeLists.txt`, `Tests/CMakeLists.txt`.

- [ ] **Step 1: 写公共头 consumer 失败测试**

创建 `Tests/Foundation/FoundationHeaderTests.cpp`：

```cpp
#include <Sparrow/Foundation/Error.h>
#include <Sparrow/Foundation/Result.h>
#include <Sparrow/Foundation/Log.h>
int main() { return sizeof(sparrow::Error) > 0 ? 0 : 1; }
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --preset windows-msvc --fresh`
Expected: FAIL，报告 `Sparrow/Foundation/Error.h` 或 `sparrow::foundation` 不存在。

- [ ] **Step 3: 创建最小 target 和 harness**

`Foundation/CMakeLists.txt` 声明 `sparrow_foundation`/`sparrow::foundation`，Public include 为 `Foundation/Public`，Private 链接 spdlog；根构建在 Platform 前 `add_subdirectory(Foundation)`。`TestHarness.h` 提供下列确定接口：

```cpp
namespace sparrow::test {
using TestFn = void(*)();
void Register(const char* name, TestFn fn);
int RunAll();
void Check(bool value, const char* expression, const char* file, int line);
}
#define SP_TEST(name) static void name(); namespace { struct name##_r { name##_r(){::sparrow::test::Register(#name,&name);} } name##_i; } static void name()
#define SP_CHECK(...) ::sparrow::test::Check(bool((__VA_ARGS__)), #__VA_ARGS__, __FILE__, __LINE__)
```

- [ ] **Step 4: 验证 GREEN**

Run: `cmake --preset windows-msvc --fresh; cmake --build --preset windows-msvc-debug --target sparrow_foundation sparrow_foundation_headers; ctest --preset windows-msvc-debug -R foundation.headers`
Expected: target 构建成功，header consumer 通过，链接行不含 Vulkan/GLFW。

- [ ] **Step 5: 提交**

```powershell
git add CMakeLists.txt Foundation Tests
git commit -m "build: add foundation module and test harness"
```

### Task 2: 以测试驱动 Error 与 Result

**Files:** Create `Foundation/Public/Sparrow/Foundation/Error.h`, `Foundation/Public/Sparrow/Foundation/Result.h`, `Tests/Foundation/ResultTests.cpp`.

- [ ] **Step 1: 写失败测试**

```cpp
SP_TEST(result_preserves_value_and_error_context) {
    sparrow::Result<int> ok{42};
    SP_CHECK(ok && ok.Value() == 42);
    auto error = sparrow::Error{sparrow::ErrorCode::InvalidArgument, "bad size"}.WithContext("CreateBuffer");
    sparrow::Result<int> failed{error};
    SP_CHECK(!failed && failed.ErrorValue().context == "CreateBuffer");
}
SP_TEST(result_moves_unique_value) {
    sparrow::Result<std::unique_ptr<int>> value{std::make_unique<int>(7)};
    auto moved = std::move(value).Value();
    SP_CHECK(*moved == 7);
}
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_foundation_tests`
Expected: FAIL，缺少 `ErrorCode`、`WithContext` 和 `Result<T>`。

- [ ] **Step 3: 写最小实现**

`Error.h` 定义 `ErrorCode { InvalidArgument, InvalidState, Unsupported, NotFound, BackendFailure }` 及 `{code,message,context}`；`Result.h` 使用 `std::variant<T, Error>`，提供 `operator bool()`、`Value()`、`ErrorValue()`，并为 `Result<void>` 使用 `std::variant<std::monostate, Error>`。所有错误访问在状态不匹配时调用 `std::terminate()`，不抛异常。

- [ ] **Step 4: 验证 GREEN 与回归**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_foundation_tests; ctest --preset windows-msvc-debug -R foundation.result`
Expected: Result 用例全部通过；移动值无复制要求。

- [ ] **Step 5: 更新 1.1/1.2 并提交**

```powershell
git add Foundation/Public Tests/Foundation openspec/changes/p1-02-add-foundation-diagnostics/tasks.md
git commit -m "feat: add foundation error and result types"
```

### Task 3: 以 Fake Sink 驱动日志 facade

**Files:** Create `Foundation/Public/Sparrow/Foundation/{SourceLocation,Log}.h`, `Foundation/Private/Log.cpp`, `Tests/Foundation/LogTests.cpp`.

- [ ] **Step 1: 写级别、源位置和过滤失败测试**

```cpp
SP_TEST(log_filters_and_preserves_source) {
    std::vector<sparrow::LogRecord> records;
    sparrow::SetLogSink([&](const auto& record){ records.push_back(record); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);
    sparrow::WriteLog({sparrow::LogLevel::Info, "skip", {"a.cpp", 3, "f"}});
    sparrow::WriteLog({sparrow::LogLevel::Error, "boom 7", {"b.cpp", 9, "g"}});
    SP_CHECK(records.size() == 1 && records[0].source.line == 9);
}
```

- [ ] **Step 2: 验证 RED**

Run: `ctest --preset windows-msvc-debug -R foundation.log --output-on-failure`
Expected: FAIL，日志 API 尚不存在。

- [ ] **Step 3: 写最小实现**

Public 定义 `SourceLocation`、`LogLevel`、`LogRecord`、`LogSink=std::function<void(const LogRecord&)>`、`SetLogSink`、`SetMinimumLogLevel`、`WriteLog`；宏 `SP_LOG_ERROR(message)` 注入 `__FILE__/__LINE__/__func__`。Private 用 mutex 保存 sink/级别，默认 sink 才调用 spdlog，测试 sink 完全绕开 spdlog。

- [ ] **Step 4: 验证 GREEN 和边界扫描**

Run: `ctest --preset windows-msvc-debug -R foundation.log; rg -n "spdlog|vulkan|GLFW" Foundation/Public`
Expected: 测试通过；`rg` 无匹配。

- [ ] **Step 5: 更新 2.1 并提交**

```powershell
git add Foundation Tests/Foundation openspec/changes/p1-02-add-foundation-diagnostics/tasks.md
git commit -m "feat: add backend-neutral logging facade"
```

### Task 4: 固化 Debug/Release 断言语义

**Files:** Create `Foundation/Public/Sparrow/Foundation/Assert.h`, `Tests/Foundation/AssertDeathProbe.cpp`, `Tests/Foundation/AssertReleaseTests.cpp`; Modify `Tests/CMakeLists.txt`.

- [ ] **Step 1: 写失败探针**

```cpp
// AssertDeathProbe.cpp
int main() { SP_ASSERT(false, "expected death"); return 0; }
// AssertReleaseTests.cpp
int sideEffects = 0; SP_ASSERT(++sideEffects == 1, "not evaluated in release");
return sideEffects == 0 ? 0 : 1;
```

- [ ] **Step 2: 验证 RED**

Run: `cmake --build --preset windows-msvc-debug --target sparrow_assert_death_probe`
Expected: FAIL，`SP_ASSERT` 未定义。

- [ ] **Step 3: 写最小断言实现**

Debug 宏在条件为假时调用 `AssertFail(expression,message,SourceLocation)`，记录 Error 后 `std::abort()`；Release 宏展开为 `((void)sizeof(bool(expression)))`，保证表达式不执行；`SP_UNREACHABLE` 始终记录并终止。CTest 将 death probe 设为 `WILL_FAIL TRUE`，Release probe 只在 Release 注册。

- [ ] **Step 4: 验证 GREEN**

Run: `cmake --build --preset windows-msvc-debug; ctest --preset windows-msvc-debug -R foundation.assert; cmake --build --preset windows-msvc-release; ctest --preset windows-msvc-release -R foundation.assert`
Expected: Debug death probe 按预期非零但 CTest 通过；Release sideEffects 保持 0。

- [ ] **Step 5: 更新 2.2 并提交**

```powershell
git add Foundation Tests openspec/changes/p1-02-add-foundation-diagnostics/tasks.md
git commit -m "test: define foundation assertion policy"
```

### Task 5: 迁移旧日志并完成门禁

**Files:** Modify `Platform/Public/SpLog.h`, `Platform/Private/SpLog.cpp`, Platform/Core/Sandbox CMake and call sites, `tasks.md`.

- [ ] **Step 1: 添加旧宏兼容编译测试**

```cpp
#include "SpLog.h"
int main() { SpLogInfo("compat message"); return 0; }
```

- [ ] **Step 2: 验证现状 RED**

Run: `rg -n "spdlog" Platform/Public Core/Public Sample`
Expected: 至少命中 `Platform/Public/SpLog.h`。

- [ ] **Step 3: 最小迁移**

让 `SpLog.h` 只包含 `Sparrow/Foundation/Log.h`，把 `SpLogTrace/Debug/Info/Warning/Error` 转发到 Sparrow 日志宏；删除 Public spdlog 类型，Platform/Core/Sandbox target 显式链接 `sparrow::foundation`。

- [ ] **Step 4: 完整验证**

Run: `ctest --preset windows-msvc-debug -L unit; cmake --build --preset windows-msvc-release; rg -n "spdlog|vulkan|GLFW" Foundation/Public; openspec.cmd validate p1-02-add-foundation-diagnostics --type change --strict --json --no-interactive`
Expected: 测试/构建通过，边界扫描无匹配，OpenSpec `valid: true`。

- [ ] **Step 5: 更新 3.1/3.2 并提交**

```powershell
git add Foundation Platform Core Sample Tests openspec/changes/p1-02-add-foundation-diagnostics/tasks.md
git commit -m "refactor: migrate diagnostics to foundation"
```

## 完成门禁

Requirement 映射：日志→Task 3/5；错误传播→Task 2；断言→Task 4；公共边界→Task 1/5。完成后先执行 `openspec-verify-change p1-02-add-foundation-diagnostics`，不要直接归档。
