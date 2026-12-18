# 第三方依赖声明 (Third-Party Notices)

SparrowEngine 随发行包附带以下第三方组件的版权与许可证信息。
本包不重新分发 Vulkan 运行时或 Khronos 组件；Vulkan loader/驱动由用户机器的 Vulkan SDK 或显卡驱动提供。

## GLFW

- 用途：窗口系统抽象（Platform 模块，编译进 `sparrow_platform`）。
- 版本：vendored（`Platform/External/glfw`）。
- 许可证：zlib/libpng License。
- 许可证文本：`licenses/glfw/LICENSE.md`。

## fmt

- 用途：日志格式化（Foundation 公共头 `Sparrow/Foundation/Log.h` 依赖其 header-only `bundled` 接口）。
- 版本：vendored（`Platform/External/spdlog/fmt`）。
- 许可证：MIT License（Copyright (c) 2012 - present, Victor Zverovich）。
- 许可证文本：`licenses/fmt/fmt.license.rst`。

## spdlog

- 用途：日志后端实现（Foundation 私有源 `Private/Log.cpp`，编译进 `sparrow_foundation`）。
- 版本：vendored（`Platform/External/spdlog`）。
- 许可证：MIT License（Copyright (c) 2015-present, Gabi Melman & spdlog contributors）。
- 完整文本：上游仓库 https://github.com/gabime/spdlog （本仓库 vendored 拷贝未附带 LICENSE 文件，故在此声明）。

## Vulkan

- 用途：图形后端（`Core/Backends/Vulkan`）与运行时加载。
- 分发方式：不重新分发。构建期使用 Vulkan SDK 的 `Vulkan::Vulkan`；运行期由用户环境提供 loader 与驱动。
- 许可证：Apache License 2.0（Khronos Group）。

## Vulkan Memory Allocator

- 用途为 Vulkan Buffer 与 Texture 分配。实现编译到 `sparrow_backend_vulkan`。
- 固定上游版本为 [GPUOpen VMA 3.3.0](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator/releases/tag/v3.3.0)，提交 `1d8f600fd424278486eade7ed3e877c99f0846b1`。
- 源码位于 `Core/Backends/Vulkan/External/VulkanMemoryAllocator`，安装包附带 MIT 许可证 `licenses/vma/LICENSE.txt`。
