# Design

## Context

参见 `proposal.md` 的 Why。当前根构建脚本通过全局 `include_directories`、`add_definitions` 和旧式输出目录变量向所有下游传播配置；Platform 同时承载 GLFW、spdlog 和 Vulkan 实现，Sample 依赖这些全局设置才能包含公共头文件。项目使用 CMake 3.26 和 C++17，目前没有 Presets、CTest 入口或第一方 target alias。

本 change 必须在不重构现有 Vulkan 代码和 C++ API 的前提下，让现有模块先获得诚实、可扩展的 target 依赖。现有公共日志头和 Vulkan 头仍会暂时暴露第三方类型，这些问题由后续 Foundation 和 RHI change 解决。

## Goals / Non-Goals

**Goals:**

- 将现有第一方模块迁移到 target 级 usage requirements。
- 建立 Windows x64 的标准配置、构建和测试入口。
- 建立 Sample、Editor 和测试的可选组件边界。
- 提供不创建窗口和 GPU 设备的最小 CTest smoke test。
- 为后续细粒度 OpenSpec change 提供统一构建约定。

**Non-Goals:**

- 不移动现有 C++ 文件或改变命名空间和公共 API。
- 不重构 Vulkan 对象结构、所有权或公共 API；仅允许为实现 MSVC/C++17 可编译性而进行等价语义的源码兼容性调整（见 Decision 8）。
- 不把 Vulkan 实现从 Platform 中拆出。
- 不创建 Foundation、RHI、Resource 或 Toolchain target。
- 不升级 C++ 标准，不引入新的包管理器或测试框架。
- 不承诺 Vulkan SDK 缺失时仍可构建现有运行时模块。

## Decisions

### 1. 根脚本只负责项目级编排

根 `CMakeLists.txt` 保留项目声明、通用选项、输出约定和 `add_subdirectory` 编排。每个模块自己的源文件、包含目录和链接依赖继续由模块目录中的 `CMakeLists.txt` 管理。

选择这一方案是为了让模块依赖在定义 target 的位置可见。备选方案是在根脚本集中声明所有 target；它会让根文件随模块增长并削弱模块自治，因此不采用。

### 2. 保留具体 target 名并增加命名空间 alias

现有 `sparrow_platform` 和 `sparrow_core` 保留，以降低迁移成本；分别增加 `sparrow::platform` 和 `sparrow::core` alias。新代码和测试优先链接 alias，具体 target 名仍用于构建命令和兼容现有脚本。

备选方案是立即把具体 target 重命名为全新的规则。该方案会制造与本 change 目标无关的兼容性变更，因此不采用。

### 3. 用 usage requirements 取代全局配置

- Platform 将 `Platform/Public` 声明为 PUBLIC include directory，将私有源码目录保持 PRIVATE。
- Core 将 `Core/Public` 声明为 PUBLIC include directory。
- Sandbox 显式链接自己实际使用的 Core 和 Platform target。
- GLFW 作为 Platform 的 PRIVATE 依赖。
- 由于当前 `SpLog.h` 和 Vulkan 公共头仍暴露第三方类型，spdlog include 和 Vulkan imported target 暂时按真实公共依赖传播；后续 change 消除泄漏后再收紧可见性。
- 平台编译定义通过 Platform target 的 `target_compile_definitions` 传播，不再由根脚本全局注入。

这比暂时保留全局设置更能暴露真实依赖，也避免后续 RHI 拆分继续建立在隐式环境之上。

### 4. 采用标准组件开关

- 使用 CMake 标准 `BUILD_TESTING` 控制测试。
- 使用 `SPARROW_BUILD_SAMPLES` 控制 Sample，默认开启。
- 使用 `SPARROW_BUILD_EDITOR` 控制当前空 Editor 目录，默认关闭。

暂不增加 Toolchain、Resource 或 Backend 开关，因为对应 target 尚不存在。对应模块创建时再引入其选项，避免无行为的预留配置。

### 5. 使用 Visual Studio 多配置 Preset

版本化 `CMakePresets.json` 提供 `windows-msvc` configure preset，使用 Visual Studio 17 2022、x64 architecture 和独立构建目录。Debug/Release 各自提供 build preset 和 test preset。

选择多配置生成器可以让 Debug 和 Release 共用一次配置，同时保留独立产物。备选的 Ninja 单配置 preset 更适合跨平台 CI，但当前 change 只承诺 Windows x64；Linux 和其他工具链由后续平台 change 增加。

### 6. 按配置隔离产物

运行时、归档库和动态库分别输出到构建树下的 `bin/<Config>` 与 `lib/<Config>`。使用现代 `CMAKE_RUNTIME_OUTPUT_DIRECTORY`、`CMAKE_ARCHIVE_OUTPUT_DIRECTORY` 和 `CMAKE_LIBRARY_OUTPUT_DIRECTORY`，并设置多配置对应变量，避免不同配置覆盖。

### 7. 使用无 GPU 的 smoke test 验证构建契约

新增一个极小测试可执行文件，只包含并链接 Core 与 Platform 公共入口，不创建窗口、Vulkan Instance 或设备。CTest 运行该程序并验证返回成功，从而同时验证：测试注册、公共 include 传播、target alias 和运行时输出路径。

本 change 不引入第三方单元测试框架；正式单元测试基础设施在后续 Foundation change 中选择，避免为一个 smoke test提前锁定框架。

### 8. 最小源码兼容性修复（已批准的范围扩展）

实施 Task 1 的构建验证时发现，现有 `Platform/Private/Graphic` 下的 Vulkan 源码使用了 MSVC/C++17 不支持的语言特性：59 处 C++20 指定初始化器（`.field = value`）和 8 处 C 风格变长数组。基线根脚本同样声明 C++17，因此基线在 MSVC 下本就无法构建。

经人工批准，本 change 允许对所涉 Vulkan 实现文件做**仅限语法层**的最小修改：

- 变长数组改为 `std::vector<T>`，并把需要指针的位置改为 `.data()`。
- 指定初始化器改为先零初始化、再逐字段赋值；字段取值与初始化顺序保持等价。
- 不改变对象结构、所有权、函数签名、控制流或 Vulkan 调用顺序。

该扩展不改变本 change 的公共接口、依赖方向或验收范围，只为使既定的 MSVC/C++17 构建入口和后续构建验收可达成。

## Risks / Trade-offs

- **[Risk] Visual Studio 17 2022 不存在时 preset 无法配置** → 配置失败信息应直接指向生成器或编译器缺失；后续可增加 Ninja/CI preset，不在本 change 中隐式回退。
- **[Risk] 现有公共头继续暴露 spdlog 和 Vulkan** → 按真实依赖暂时传播 include/link requirements，并在 Foundation/RHI change 中移除泄漏。
- **[Risk] 迁移全局 include 后暴露未声明依赖** → 逐个 target 显式补充真实依赖，不恢复全局 include 作为兼容措施。
- **[Risk] Editor 当前没有可构建 target** → 默认关闭 Editor；开启时只进入其目录，不为满足选项创建虚假功能。
- **[Trade-off] 首个 smoke test 只证明构建契约，不证明渲染行为** → 渲染验证由后续 Vulkan 和 MVP verification changes 覆盖。

## Migration Plan

1. 增加项目选项、Preset 和现代输出目录约定。
2. 将 Platform 的 include、定义和第三方依赖迁移到 `sparrow_platform`。
3. 将 Core 的 include 和依赖迁移到 `sparrow_core`。
4. 让 Sandbox 显式链接所使用的模块，并按选项控制子目录。
5. 接入 CTest 和无 GPU smoke test。
6. 使用 Debug/Release build preset 和 test preset验证迁移。

如果迁移导致无法恢复的构建问题，可以逐项回退本 change 的 CMake 修改；本 change 不修改 C++ 运行时行为或资源格式，因此不需要数据迁移。
