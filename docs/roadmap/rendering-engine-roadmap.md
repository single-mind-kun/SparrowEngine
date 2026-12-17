# SparrowEngine 渲染引擎路线图

## 1. 路线图使用方式

路线图描述长期演进顺序，但不代表所有条目已经成为实现承诺。只有进入 OpenSpec change 的能力才具有当前需求、任务和验收义务。

层级划分：

```text
Vision
  -> Phase
      -> OpenSpec Change
          -> OpenSpec Task
              -> Superpowers Step
```

一个 change 应只交付一个主要能力，通常包含 3～8 个 OpenSpec task，预计在 0.5～2 个开发日内完成，并可独立构建、测试、验证和归档。OpenSpec task 再由 Superpowers 拆成测试先行的 2～5 分钟步骤。

## 2. Phase 1：Rendering MVP

| ID | Change | 交付能力 | 主要前置 |
|---|---|---|---|
| P1.C01 | `p1-01-establish-target-based-cmake` | Target 级 CMake、选项、Presets、CTest 基础 | 无 |
| P1.C02 | `p1-02-add-foundation-diagnostics` | 基础类型、Result/Error、断言和日志 | P1.C01 |
| P1.C03 | `p1-03-define-platform-window-contract` | Window、事件、尺寸和 NativeHandle 接口 | P1.C02 |
| P1.C04 | `p1-04-add-glfw-window-backend` | GLFW 窗口后端和事件循环 | P1.C03 |
| P1.C05 | `p1-05-define-rhi-core-contracts` | 后端无关 RHI 接口和 Fake Backend | P1.C02 |
| P1.C06 | `p1-06-add-vulkan-instance-and-surface` | Instance、Validation、Debug Messenger、Surface | P1.C04、P1.C05 |
| P1.C07 | `p1-07-add-vulkan-device-and-queues` | Physical/Logical Device 和 Queue | P1.C06 |
| P1.C08 | `p1-08-add-vulkan-swapchain` | Swapchain、Image、Image View 和 Present | P1.C07 |
| P1.C09 | `p1-09-add-vulkan-command-submission` | Command Pool/List、Fence、Semaphore、Submit | P1.C07 |
| P1.C10 | `p1-10-add-shader-build-step` | Shader 编译和增量构建 | P1.C01 |
| P1.C11 | `p1-11-add-rhi-buffer-resources` | Buffer、Vertex Buffer 和上传 | P1.C09 |
| P1.C12 | `p1-12-add-rhi-graphics-pipeline` | Shader Module、Pipeline Layout 和 Graphics Pipeline | P1.C10、P1.C11 |
| P1.C13 | `p1-13-add-renderer-frame-lifecycle` | BeginFrame、Record、Submit、Present | P1.C08、P1.C09 |
| P1.C14 | `p1-14-render-mvp-triangle` | 仅通过公共 Renderer/RHI 绘制三角形 | P1.C12、P1.C13 |
| P1.C15 | `p1-15-handle-swapchain-resize` | Resize、最小化、OutOfDate 和恢复 | P1.C14 |
| P1.C16 | `p1-16-add-mvp-verification-suite` | CPU、Fake RHI、GPU smoke 和泄漏检查 | P1.C15 |
| P1.C17 | `p1-17-add-mvp-install-package` | Install、运行时资源布局和 ZIP 包 | P1.C16 |

Phase 1 完成标准：Windows x64 Debug/Release 可复现构建，安装目录中的 Sandbox 可绘制三角形并处理窗口大小变化，目标 Debug 验证流程无 Vulkan Validation error。

## 3. Phase 2：Production RHI

各 change 的 OpenSpec、Superpowers 实施步骤、前置依赖与合并顺序见 [Phase 2 执行计划](phase-2-production-rhi-plan.md)。普通 change 通过增量 Debug 构建后合并，C03、C06、C10 与 C16 执行[累计验证](../testing/phase-2-verification.md)。

| ID | Change | 交付能力 |
|---|---|---|
| P2.C01 | `p2-01-add-rhi-texture-resources` | Texture、Image View、格式与维度 |
| P2.C02 | `p2-02-add-rhi-sampler-resources` | Sampler 和采样参数 |
| P2.C03 | `p2-03-add-rhi-render-targets` | Color/Depth Attachment |
| P2.C04 | `p2-04-add-rhi-resource-views` | Shader Resource、Storage 和 Constant View |
| P2.C05 | `p2-05-add-rhi-binding-layouts` | Binding/Descriptor Layout |
| P2.C06 | `p2-06-add-rhi-resource-bindings` | Descriptor Pool、Set 和动态绑定 |
| P2.C07 | `p2-07-add-gpu-memory-allocator` | GPU 内存分配策略与 VMA 集成 |
| P2.C08 | `p2-08-add-resource-upload-queue` | Staging 和批量上传 |
| P2.C09 | `p2-09-add-rhi-resource-barriers` | Resource State 和 Transition |
| P2.C10 | `p2-10-add-multi-frame-contexts` | Frames In Flight 和每帧回收 |
| P2.C11 | `p2-11-add-pipeline-cache` | Pipeline Cache 持久化 |
| P2.C12 | `p2-12-add-shader-reflection` | Binding、Vertex Input 和 Push Constant 反射 |
| P2.C13 | `p2-13-add-rhi-capability-query` | Feature、Limit 和 Format Capability |
| P2.C14 | `p2-14-add-rhi-debug-markers` | GPU Marker 和对象命名 |
| P2.C15 | `p2-15-add-rhi-timestamp-queries` | GPU 时间戳查询 |
| P2.C16 | `p2-16-add-rhi-conformance-suite` | Fake/Vulkan 统一契约测试 |

## 4. Phase 3：Resource Pipeline

| ID | Change | 交付能力 |
|---|---|---|
| P3.C01 | `p3-01-define-asset-identifiers` | Asset ID、类型和版本 |
| P3.C02 | `p3-02-define-runtime-asset-format` | 稳定二进制资源格式 |
| P3.C03 | `p3-03-add-asset-registry` | ID 到资源元数据映射 |
| P3.C04 | `p3-04-add-resource-handle-lifecycle` | 引用、状态和销毁 |
| P3.C05 | `p3-05-add-synchronous-resource-loader` | 最小同步加载链路 |
| P3.C06 | `p3-06-add-asynchronous-resource-loader` | 后台 IO 和加载状态 |
| P3.C07 | `p3-07-add-gpu-resource-upload` | CPU Asset 到 GPU Resource |
| P3.C08 | `p3-08-add-shader-asset-cooker` | Shader、反射和变体产物 |
| P3.C09 | `p3-09-add-texture-asset-cooker` | Texture 转换、Mip 和压缩 |
| P3.C10 | `p3-10-add-gltf-mesh-importer` | glTF Mesh 导入 |
| P3.C11 | `p3-11-add-mesh-asset-cooker` | Mesh 优化和运行时格式 |
| P3.C12 | `p3-12-add-asset-package-format` | 多资源打包和索引 |
| P3.C13 | `p3-13-add-runtime-package-mounting` | 运行时挂载和查询 |
| P3.C14 | `p3-14-add-content-hash-cache` | 内容哈希和增量构建 |
| P3.C15 | `p3-15-add-resource-hot-reload` | 资源检测和安全替换 |

## 5. Phase 4：Modern Renderer

| ID | Change | 交付能力 |
|---|---|---|
| P4.C01 | `p4-01-add-render-view` | Camera、View 和 Projection |
| P4.C02 | `p4-02-add-render-scene` | 渲染专用场景表示 |
| P4.C03 | `p4-03-add-mesh-render-items` | Mesh 提交和 Draw Item |
| P4.C04 | `p4-04-add-depth-buffering` | Depth Attachment 和 Depth Test |
| P4.C05 | `p4-05-add-material-layouts` | Material 参数与资源槽位 |
| P4.C06 | `p4-06-add-material-instances` | Material Instance 和参数覆盖 |
| P4.C07 | `p4-07-add-pbr-metallic-roughness` | 基础 PBR |
| P4.C08 | `p4-08-add-directional-lights` | Directional Light |
| P4.C09 | `p4-09-add-point-and-spot-lights` | Point/Spot Light |
| P4.C10 | `p4-10-add-directional-shadows` | Directional Shadow 基础链路 |
| P4.C11 | `p4-11-add-image-based-lighting` | Environment Map 和 IBL |
| P4.C12 | `p4-12-add-hdr-rendering` | HDR 中间结果 |
| P4.C13 | `p4-13-add-tone-mapping` | Tone Mapping 和 Gamma |
| P4.C14 | `p4-14-add-frustum-culling` | CPU Frustum Culling |
| P4.C15 | `p4-15-add-mesh-instancing` | Instanced Draw |
| P4.C16 | `p4-16-add-render-debug-views` | Normal、Depth 和 Lighting 调试视图 |
| P4.C17 | `p4-17-add-post-process-chain` | 可组合后处理链 |

## 6. Phase 5：Render Graph 与性能架构

| ID | Change | 交付能力 |
|---|---|---|
| P5.C01 | `p5-01-define-render-graph-model` | Resource、Pass 和读写声明 |
| P5.C02 | `p5-02-add-render-graph-validation` | 循环、无效资源和冲突检查 |
| P5.C03 | `p5-03-add-render-graph-compiler` | Pass 排序和依赖编译 |
| P5.C04 | `p5-04-add-render-resource-lifetimes` | 首次和最后使用分析 |
| P5.C05 | `p5-05-add-automatic-resource-barriers` | 自动状态转换 |
| P5.C06 | `p5-06-add-transient-resource-pool` | 临时资源复用 |
| P5.C07 | `p5-07-add-render-graph-execution` | 编译图执行 |
| P5.C08 | `p5-08-migrate-renderer-to-render-graph` | Renderer 迁移 |
| P5.C09 | `p5-09-add-parallel-command-recording` | 多线程命令录制 |
| P5.C10 | `p5-10-add-async-compute-scheduling` | Graphics/Compute Queue 调度 |
| P5.C11 | `p5-11-add-indirect-rendering` | Indirect Draw |
| P5.C12 | `p5-12-add-gpu-frustum-culling` | GPU Culling |
| P5.C13 | `p5-13-add-frame-profiler` | CPU/GPU 帧级性能数据 |

## 7. Phase 6：Rendering Toolchain 与 Editor

| ID | Change | 交付能力 |
|---|---|---|
| P6.C01 | `p6-01-add-editor-application-shell` | Editor 窗口和 Docking |
| P6.C02 | `p6-02-add-asset-browser` | 资源浏览和状态展示 |
| P6.C03 | `p6-03-add-material-inspector` | Material 参数编辑 |
| P6.C04 | `p6-04-add-shader-error-console` | Shader 编译错误定位 |
| P6.C05 | `p6-05-add-render-graph-viewer` | Pass/Resource 图查看 |
| P6.C06 | `p6-06-add-gpu-resource-viewer` | Texture/Buffer 查看 |
| P6.C07 | `p6-07-add-pipeline-inspector` | Pipeline 状态检查 |
| P6.C08 | `p6-08-add-frame-profiler-ui` | CPU/GPU 时间线 |
| P6.C09 | `p6-09-add-renderdoc-integration` | RenderDoc 启动和捕获 |
| P6.C10 | `p6-10-add-live-render-settings` | 实时渲染参数调整 |

## 8. Phase 7：Multi-Backend 与跨平台

| ID | Change | 交付能力 |
|---|---|---|
| P7.C01 | `p7-01-formalize-backend-feature-contract` | 多后端能力协商规则 |
| P7.C02 | `p7-02-add-multi-target-shader-builds` | SPIR-V、DXIL 和 Metal 产物 |
| P7.C03 | `p7-03-add-d3d12-instance-device` | D3D12 Adapter、Device 和 Queue |
| P7.C04 | `p7-04-add-d3d12-swapchain` | DXGI Swapchain |
| P7.C05 | `p7-05-add-d3d12-resources` | Buffer、Texture 和 Descriptor |
| P7.C06 | `p7-06-add-d3d12-command-submission` | Command List 和同步 |
| P7.C07 | `p7-07-add-d3d12-graphics-pipeline` | Root Signature 和 PSO |
| P7.C08 | `p7-08-pass-d3d12-rhi-conformance` | D3D12 契约测试 |
| P7.C09 | `p7-09-add-linux-platform-window` | Linux Window 和 NativeHandle |
| P7.C10 | `p7-10-add-macos-platform-window` | macOS Window 和 NativeHandle |
| P7.C11 | `p7-11-add-metal-device-and-swapchain` | Metal 基础后端 |
| P7.C12 | `p7-12-add-metal-resources-and-pipeline` | Metal 资源与 Pipeline |
| P7.C13 | `p7-13-pass-metal-rhi-conformance` | Metal 契约测试 |
| P7.C14 | `p7-14-add-cross-backend-image-tests` | 多后端截图容差比较 |

## 9. Phase 8：Advanced Rendering Backlog

以下 change 仅作为长期候选，进入对应研发周期后再确定需求和顺序：

- `p8-add-clustered-lighting`
- `p8-add-deferred-rendering`
- `p8-add-temporal-anti-aliasing`
- `p8-add-screen-space-ambient-occlusion`
- `p8-add-screen-space-reflections`
- `p8-add-volumetric-lighting`
- `p8-add-ray-tracing-foundation`
- `p8-add-ray-traced-shadows`
- `p8-add-mesh-shader-pipeline`
- `p8-add-virtual-texturing`
- `p8-add-gpu-driven-scene`
- `p8-add-upscaler-integration`
- `p8-add-large-scene-streaming`

## 10. Change 完成门禁

Phase 2 采用[分层验证与合并流程](phase-2-production-rhi-plan.md)。以下门禁描述 Phase 1 的验证基线；Phase 2 在保留验收项的基础上按关键 change 和阶段结束时点集中执行回归。

每个 change 只有满足以下条件才能归档：

- 所有 OpenSpec task 完成。
- 新增行为经历测试先行的 Red/Green 循环。
- 目标模块测试和完整 CPU 回归测试通过。
- 涉及具体 Backend 时运行对应 GPU 集成测试。
- 公共接口和模块依赖检查通过。
- Debug 和 Release 构建满足该 change 的验收范围。
- OpenSpec Verify 没有 CRITICAL 问题。
- Delta spec 已同步为主 spec，change 已归档。
