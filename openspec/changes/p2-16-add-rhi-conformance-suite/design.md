# Design

## Context

Phase 1 已注册单元、架构、GPU 和安装测试。Fake 用于 CPU 契约，Vulkan 已有 fixture 与真实 GPU smoke。 直接前置为 P2.C03、P2.C06、P2.C07、P2.C08、P2.C09、P2.C10、P2.C11、P2.C12、P2.C13、P2.C14、P2.C15。

## Goals / Non-Goals

**Goals**

- 交付共享契约矩阵。
- 交付环境与能力区分。
- 交付阶段验证入口。

**Non-Goals**

- 统一契约覆盖 Fake/Vulkan，D3D12 与 Metal 接入留在 Phase 7。

## Decisions

同一组用例通过 Fixture 工厂在 Fake/Vulkan 上实例化。保持窗口和设备准备在 fixture 内部，适配可选 feature，Vulkan 运行统一统计 Validation，最终回归同时覆盖 Phase 1 入口。

- **共享契约矩阵**。共享 case 覆盖资源、绑定、上传读回、barrier 原子失败、帧/时间戳与 capability；分别注册 rhi.conformance-fake 和 rhi.conformance-vulkan。
- **环境与能力区分**。Debug Vulkan fixture 显式启用 Validation，统计被调用的必需 case；Optional case 按单项理由报告，初始化/验证错误不得被 SKIP 吞掉。
- **阶段验证入口**。为消费者引用 Phase 2 公共头但只链接导出 target；运行 Phase 门禁，记录 commit、SDK/驱动、CTest 结果及跳过的可选能力，阶段状态在通过后更新。

## Risks / Trade-offs

- 汇总时断言必需 GPU 用例确实运行；对可选项记录跳过原因以便核对。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"` 为实施期间的改动范围测试。合并使用 `Phase` 门禁，验证分层见 [Phase 2 验证流程](../../../docs/testing/phase-2-verification.md)。
