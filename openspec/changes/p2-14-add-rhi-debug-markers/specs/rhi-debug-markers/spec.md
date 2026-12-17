# Spec Delta

## Purpose

GPU 调试标记由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## ADDED Requirements

### Requirement: 命令标签

Recording 命令列表 SHALL 支持 push、pop 和 insert debug marker，并校验嵌套与状态。

#### Scenario: 标签嵌套错误

- **WHEN** 未 push 就 pop，或仍有打开的 label 时 End
- **THEN** 返回 InvalidState；调用方可补齐后 End

### Requirement: 对象名称

逻辑设备 SHALL 可按类型为 Buffer、Texture、Pipeline、CommandList 设置调试名称。

#### Scenario: 命名外部设备对象

- **WHEN** 给另一设备的 Buffer 设置名称
- **THEN** 返回 InvalidHandle，未调用后端 API

### Requirement: 可选扩展回退

缺少调试扩展或入口点时，合法 debug marker 和名称调用 SHALL 成功并保持渲染行为。

#### Scenario: 扩展关闭

- **WHEN** 创建设备时不启用调试扩展后录制标签并绘制
- **THEN** 绘制成功，Vulkan debug-utils 调用数为零
