# Spec Delta

## Purpose

持久化 Pipeline Cache由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## ADDED Requirements

### Requirement: 读取和兼容性

开启缓存时 SHALL 校验文件长度、应用版本、vendorID、deviceID 与 pipelineCacheUUID，并报告命中或回退。

#### Scenario: 缓存损坏或不匹配

- **WHEN** 读取截断文件或 UUID 匹配失败的文件
- **THEN** 用空缓存继续创建 pipeline，记录诊断

### Requirement: 创建和并发

设备 MUST 在 graphics pipeline 创建中使用同一有效 cache，并协调访问与 snapshot。

#### Scenario: 并行创建和保存

- **WHEN** 两个线程创建 pipeline，同时请求序列化
- **THEN** cache 访问受同一互斥保护，仍可返回可用 pipeline

### Requirement: 原子保存

保存 SHALL 在同目录临时文件写完后替换正式文件，写入错误保留之前的缓存和管线功能。

#### Scenario: 保存失败

- **WHEN** 正式缓存已存在时注入替换失败
- **THEN** 旧缓存可读，临时文件回收，诊断可定位路径
