# SparrowEngine

SparrowEngine 是用于个人学习的 C++ 渲染引擎。当前可运行的基线是 Windows x64 上的 Vulkan 1.3 Rendering MVP。

## 快速开始

安装 Visual Studio 2022 C++ 工具链、CMake 3.26+ 和 Vulkan SDK。在仓库根目录运行以下命令。

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
.\build\windows-msvc\bin\Debug\SandBox.exe --frames 300
```

从 [Sandbox 入口](Sample/SandBox/Main.cpp) 和 [应用组装](Core/Private/SpApplication.cpp) 开始，沿着 [Renderer 帧循环](Core/Renderer/Private/Renderer.cpp)、[三角形 Pass](Core/Renderer/Private/Passes/TrianglePass.cpp) 阅读 [公共 RHI](Core/RHI/Public/Sparrow/RHI)。[Vulkan Backend](Core/Backends/Vulkan/Private) 实现这些接口，[Fake RHI](Tests/Fakes/RHI) 用于 CPU 契约测试。模块间的依赖见 [架构规则](docs/architecture/module-dependency-rules.md)。

## 阶段进度

| Phase | 状态 | 交付重点与阅读入口 |
|---|---|---|
| 1 · Rendering MVP | 已完成 | Windows Debug/Release、GLFW 窗口、Vulkan 三角形、resize 和安装包。[实现导读](docs/guides/phase-1-implementation-handoff-guide.md) · [验收](docs/testing/phase-1-verification.md) |
| 2 · Production RHI | 需求已拆解 | Texture、Sampler、附件与绑定、GPU 内存与上传、同步和帧回收、Pipeline Cache、反射、诊断和契约测试。[执行顺序与各 change](docs/roadmap/phase-2-production-rhi-plan.md) · [验证](docs/testing/phase-2-verification.md) |
| 3 · Resource Pipeline | 路线图 | Asset ID、Cooker、资源加载、打包和热更新 |
| 4 · Modern Renderer | 路线图 | 场景、材质、PBR、光照、阴影和后处理 |
| 5 · Render Graph 与性能架构 | 路线图 | 图编译、资源生命周期、自动 barrier 与并行提交 |
| 6 · Rendering Toolchain 与 Editor | 路线图 | 编辑器、资源与管线检查器、帧分析与 RenderDoc |
| 7 · Multi-Backend 与跨平台 | 路线图 | D3D12、Metal、Linux/macOS 与跨后端一致性 |
| 8 · Advanced Rendering Backlog | 候选 | TAA、SSAO、光追、虚拟纹理与 GPU 驱动渲染 |

查看[完整路线图](docs/roadmap/rendering-engine-roadmap.md)与[已生效的 OpenSpec 规格](openspec/specs)。

此引擎仅用于个人学习使用，非商业用途。
