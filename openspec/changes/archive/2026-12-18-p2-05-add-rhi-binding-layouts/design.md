# Design

## Context

`VulkanPipeline.cpp` 为 MVP 创建没有 set 的 pipeline layout。 直接前置为 P2.C02、P2.C04。

## Goals / Non-Goals

**Goals**

- 交付绑定槽描述。
- 交付布局顺序和兼容性。
- 交付管线布局创建。

**Non-Goals**

- 可变 descriptor 数组与 bindless 留待后续设计。

## Decisions

在 RHI 定义每个 set 的不可变 IBindingLayout，pipeline 描述持有有序布局引用。将 binding 按编号规范化，保留 MVP 空布局。固定 descriptor count 与 stage mask，descriptor indexing 留到后续需求。

- **绑定槽描述**。支持 sampled/storage image、sampler、constant/storage buffer；count 大于零；只接受 vertex/fragment bit；dynamic 仅 buffer。
- **布局顺序和兼容性**。用排序后的完整 slot tuple 比较签名；禁止同 set 的重复 binding；拒绝外部设备 layout。
- **管线布局创建**。扩展 VulkanPipelineApi 捕获 set 顺序和对齐的 push constant 范围；检查 stage 重复与 maxPushConstantsSize，失败回滚已创建的对象。

## Risks / Trade-offs

- 结构签名使用规范化条目进行完整比较；哈希只能作为查找优化。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"` 为实施期间的改动范围测试。合并使用 `Compile` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
