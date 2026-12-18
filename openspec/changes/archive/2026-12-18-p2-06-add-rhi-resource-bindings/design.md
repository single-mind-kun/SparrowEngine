# Design

## Context

`CommandList.h` 现有 bind 只支持 graphics pipeline 和 vertex buffer。 直接前置为 P2.C04、P2.C05。

## Goals / Non-Goals

**Goals**

- 交付资源集创建。
- 交付绑定与动态偏移。
- 交付Descriptor Pool 生命周期。

**Non-Goals**

- 更新中的 set 使用新建替换方式；多帧业务回收由 C10 完成。

## Decisions

使用完整写入创建不可变 IResourceBindingSet。单次创建校验整批，私有 descriptor pools 按类型容量分配，以共享记录保护 set 及其资源直至 command 完成。旧空布局 draw 继续工作。

- **资源集创建**。按 (binding,arrayIndex) 展开并构建完整覆盖表，校验重复项和视图类型，在成功后才分配/写入 VkDescriptorSet。
- **绑定与动态偏移**。先匹配 set index 和结构签名，再检查 offset 数量、alignment 与 view 的最终范围；Draw 检查所有必需 set 已绑定。
- **Descriptor Pool 生命周期**。区分 out-of-pool/fragmented 与其它失败；重试只处理前两者。CommandList 保存共享引用至安全 Reset 或销毁。GPU smoke 在 C06 使用 sampler 独立写入和 dynamic constant draw。

## Risks / Trade-offs

- 池容量不足可切换至新池；真正设备错误按原 Error 返回，避免无限重试。
- 公共头文件保持 C++17 与后端隔离，新增接口与 Phase 1 调用路径一同编译。

## Validation

`ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"` 为实施期间的改动范围测试。合并使用 `Bindings` 门禁，验证分层见 [Phase 2 验证流程](../../../../docs/testing/phase-2-verification.md)。
