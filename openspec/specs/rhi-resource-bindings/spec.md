# rhi-resource-bindings Specification

## Purpose

资源绑定由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 资源集创建

设备 SHALL 按布局检查资源类型、数组范围、归属及必需槽填充，失败时不可见部分 set。

#### Scenario: 缺少数组项或混入外部设备

- **WHEN** 数组声明 2 项仅写入一项，或任一 sampler 来自另一设备
- **THEN** 返回 InvalidArgument 或 InvalidHandle，原生 descriptor 更新次数为零

### Requirement: 绑定与动态偏移

命令列表 SHALL 在 Recording 中对当前 pipeline 绑定资源集，dynamic offset 按 binding、arrayIndex 递增传递。

#### Scenario: 偏移不对齐

- **WHEN** 给一项 alignment=256 的 dynamic constant slot 传入 128，或最终范围超出 Buffer
- **THEN** 返回 InvalidArgument 或 OutOfRange，保留原绑定

### Requirement: Descriptor Pool 生命周期

后端 SHALL 回收创建失败与完成后的分配，记录中及 Pending 的 set MUST 继续有效。

#### Scenario: Pool 用尽后再次分配

- **WHEN** 一个 pool 无法分配后申请下一个，并在 fence 完成前释放 set wrapper
- **THEN** 新分配正常，旧 descriptor 仍可完成提交；完成并 Reset 后才返还分配
