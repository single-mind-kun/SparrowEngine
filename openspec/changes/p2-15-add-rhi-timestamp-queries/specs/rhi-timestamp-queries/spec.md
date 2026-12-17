# Spec Delta

## Purpose

GPU 时间戳查询由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## ADDED Requirements

### Requirement: 池创建与记录

设备 SHALL 在支持时间戳的 graphics queue 上创建池，命令列表 SHALL 校验 reset/write 的范围、归属和记录状态。

#### Scenario: 无时间戳能力

- **WHEN** graphics queue 的 timestampValidBits 为 0 后请求查询池
- **THEN** 返回 Unsupported，后端未创建 query pool

### Requirement: 结果读取

读取 SHALL 提供逐 slot availability，并在结果尚未就绪时立即返回。

#### Scenario: 提交尚未完成

- **WHEN** 写入时间戳后在 fence signal 前读取
- **THEN** 状态为 NotReady，无阻塞；完成后可得到原始 ticks

### Requirement: 时间差转换

调用方 SHALL 能用同一池的可用结果按 valid bits 计算一次回绕内时间差。

#### Scenario: 低位回绕

- **WHEN** validBits=8，begin=250，end=4，period=2 ns
- **THEN** 转换返回 20 ns；validBits=64 的实现无移位溢出
