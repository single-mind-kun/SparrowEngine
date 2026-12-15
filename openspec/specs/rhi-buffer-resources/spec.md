# rhi-buffer-resources Specification

## Purpose

为 RHI 提供后端无关的 Buffer 描述、创建、数据上传和生命周期行为，以支持 MVP Vertex Buffer 和后续资源扩展。

## Requirements

### Requirement: Buffer 描述符校验
RHI MUST 校验 Buffer 大小、usage 和内存访问组合，并在无效时返回结构化参数错误。

#### Scenario: 创建有效 Vertex Buffer
- **WHEN** 描述符包含非零大小、Vertex usage 和支持的内存访问
- **THEN** Device 返回有效 Buffer 对象

#### Scenario: 零大小 Buffer
- **WHEN** 描述符大小为零
- **THEN** Device 返回 InvalidArgument 且不创建后端资源

### Requirement: MVP 数据上传
RHI SHALL 支持把调用方提供的字节范围完整写入 MVP 使用的 host-visible Buffer。

#### Scenario: 上传顶点数据
- **WHEN** 调用方上传不超过 Buffer 大小的连续顶点数据
- **THEN** 后端内存中的对应字节与输入一致

#### Scenario: 上传越界
- **WHEN** offset 与数据长度超过 Buffer 容量
- **THEN** 上传返回 OutOfRange 且不写入部分数据

### Requirement: Buffer 生命周期
Buffer MUST 由创建它的 Device 拥有后端关联，并在销毁后拒绝映射、上传或命令引用。

#### Scenario: 销毁 Buffer
- **WHEN** 有效 Buffer 被销毁
- **THEN** 后端内存和 Buffer handle 释放一次，后续操作返回 InvalidHandle

### Requirement: Fake 与 Vulkan 一致契约
Fake Backend 和 Vulkan Backend MUST 对 Buffer 描述符校验、越界行为和无效 Handle 返回一致错误类别。

#### Scenario: 运行 Buffer 契约测试
- **WHEN** 同一组 Buffer 契约用例分别针对 Fake 和 Vulkan Backend 执行
- **THEN** 两个 Backend 对可比较行为返回相同成功或错误类别
