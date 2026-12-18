# rhi-resource-upload Specification

## Purpose

批量资源上传由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 上传批次与范围

队列 SHALL 校验 Buffer/Texture copy destination、区域、pitch 和输入长度，并在入队时复制调用方内存。

#### Scenario: 无效行跨度

- **WHEN** 宽 8 的 RGBA8 纹理提交 24 字节 row pitch
- **THEN** 返回 InvalidArgument，未追加请求

### Requirement: Staging 与批量提交

队列 MUST 把多个请求放入同一次 graphics queue 提交，并返回能查询完成的 ticket。

#### Scenario: 批量上传

- **WHEN** 通过一次 Submit 写入两个不相交的缓冲区区域
- **THEN** Fake 记录一次 submit，目标范围收到原始数据，ticket 在 fence 信号后可回收

### Requirement: 上传失败恢复

队列 MUST 在提交失败时保持可重新提交，在成功提交完成前禁止重用其 staging 和命令上下文。

#### Scenario: 提交失败后重试

- **WHEN** 第一次提交故障，第二次提交成功，随后连续 Poll
- **THEN** 失败时批次仍可重试且未发布 ticket；成功后仅释放一次 staging
