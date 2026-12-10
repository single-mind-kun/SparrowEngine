# SparrowEngine 渲染引擎愿景

## 1. 产品定位

SparrowEngine 的长期目标是成为一个模块化、跨平台、图形 API 无关的现代实时渲染引擎。它面向渲染技术学习、实验和中小型实时图形应用，重点建设稳定的 RHI、可扩展的 Renderer、Render Graph、资源构建管线、Shader 工具链、性能诊断能力以及多图形后端。

SparrowEngine 不是完整游戏引擎。物理、音频、网络、玩法框架和通用 ECS 不属于渲染引擎核心范围；如应用需要这些能力，应通过上层系统组合，而不是让其侵入渲染模块。

## 2. 长期目标

引擎完成长期演进后应具备以下能力：

- 通过统一 RHI 支持 Vulkan、D3D12 和 Metal。
- 支持 Windows、Linux 和 macOS 的窗口、输入和图形表面创建。
- 支持 Buffer、Texture、Sampler、Pipeline、Command List、同步对象和查询对象等 GPU 资源。
- 通过 Render Graph 描述 Pass、资源读写关系、生命周期和同步。
- 提供 PBR、灯光、阴影、IBL、HDR、后处理和调试视图等现代实时渲染能力。
- 提供 Shader 编译、反射、变体、资源导入、Asset Cooker 和运行时资源包。
- 支持多线程命令录制、异步计算、GPU Driven Rendering 和性能分析。
- 提供面向渲染开发的 Editor、Render Graph Viewer、GPU Resource Viewer 和 Frame Profiler。
- 通过构建、单元测试、RHI 契约测试、GPU 集成测试和跨后端图像测试保证质量。

## 3. 架构分层

### 3.1 Platform

Platform 提供操作系统和窗口系统抽象，包括窗口、事件、时间、文件、线程、动态库和原生窗口句柄。Platform 不拥有渲染策略，也不得暴露 Vulkan、D3D12 或 Metal 的渲染对象。

### 3.2 Core

Core 包含渲染引擎核心运行时：

- Foundation：基础类型、错误处理、日志、断言和通用工具。
- RHI：图形 API 无关的资源和命令接口。
- Backends：Vulkan、D3D12 和 Metal 的具体实现。
- RenderGraph：渲染 Pass、资源依赖、生命周期和同步编排。
- Renderer：帧生命周期、渲染流程和现代渲染功能。
- RenderScene：只面向渲染的数据表示，不承担游戏逻辑职责。
- Profiling：CPU/GPU 标记、时间戳和帧级性能数据。

### 3.3 Resource

Resource 负责 Asset ID、资源格式、资源注册、加载、缓存、CPU/GPU 生命周期和运行时资源包。资源格式必须带版本，运行时资源系统不得依赖 Application。

### 3.4 Toolchain

Toolchain 提供 Shader Compiler、Shader Reflection、Asset Importer、Asset Cooker、Asset Packer 和代码生成工具。工具链可依赖稳定的资源格式，但不得成为运行时程序的必需链接依赖。

### 3.5 Application

Application 是依赖组装入口，包括 Sandbox、Editor 和专用测试程序。Application 选择需要链接的图形后端，但业务代码只能通过公共 Platform、RHI、Renderer 和 Resource 接口工作。

## 4. 核心架构原则

1. **公共接口与后端实现分离**：公共头文件不得出现 `Vk*`、`ID3D12*` 或 Metal 后端类型。
2. **Target 级依赖**：所有包含目录、编译定义、编译选项和链接库必须通过具体 CMake target 传播。
3. **单向依赖**：模块依赖必须构成有向无环图，不允许通过前置声明或全局头文件隐藏循环依赖。
4. **应用负责组装**：具体后端选择发生在 Application 的组合根，Renderer 不创建具体后端类型。
5. **资源格式稳定**：离线工具和运行时通过带版本的数据格式通信，不共享工具内部实现。
6. **能力查询代替隐含假设**：后端通过 Capability 和 Limit 报告支持能力，Renderer 不假设所有设备特性一致。
7. **测试替身优先**：RHI 必须允许 Fake Backend，使 Renderer 的大部分行为可在没有 GPU 的环境中验证。
8. **纵向增量交付**：每个 OpenSpec change 必须产生一个可独立构建和验证的能力。
9. **证据先于完成声明**：构建、测试和验证必须使用当前提交的新鲜输出。

## 5. 第一阶段 MVP

第一阶段只交付从窗口到 Present 的最小纵向切片：

```text
GLFW Window
  -> Native Window Handle
  -> RHI Factory
  -> Vulkan Backend
  -> Device / Queue / Swapchain
  -> Command List / Synchronization
  -> Buffer / Shader / Pipeline
  -> Renderer Frame Lifecycle
  -> RGB Triangle
  -> Present / Resize
```

MVP 的完成标准：

- Windows x64 Debug 和 Release 可通过 CMake Presets 构建。
- Sandbox 仅通过公共接口绘制 RGB 三角形。
- 窗口调整大小、最小化和恢复不会导致无效 Swapchain 操作。
- Debug 模式的目标验证流程没有 Vulkan Validation error。
- CPU 测试不要求 Vulkan 设备；GPU 测试单独标记。
- 安装目录不依赖源码目录即可运行 Sandbox。

Render Graph、完整资源系统、PBR、Editor 和其他图形后端明确不属于 MVP，但 MVP 的公共边界不得阻碍这些后续能力。

## 6. 质量属性

- **可移植性**：平台和图形 API 相关实现必须位于专用模块。
- **可测试性**：核心算法、Renderer 编排和资源状态机应支持 CPU-only 测试。
- **可诊断性**：错误信息必须包含操作、对象和后端错误上下文。
- **可维护性**：文件和 target 应具有单一职责，公共 API 保持最小化。
- **可复现性**：依赖版本、Shader 产物和构建配置必须可追踪。
- **性能可观测性**：后续阶段中的优化必须由 CPU/GPU 测量结果驱动。

## 7. 规范与交付模型

OpenSpec 是已承诺行为的规范来源，Superpowers 是设计、任务拆解、TDD 执行和完成验证的方法。长期功能保存在 roadmap；只有进入开发阶段的能力才创建 OpenSpec change。每个 change 完成 apply、verify 和 archive 后，其 delta spec 才同步为系统当前能力。
