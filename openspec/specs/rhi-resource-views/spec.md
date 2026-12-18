# rhi-resource-views Specification

## Purpose

资源视图由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: Sampled 和 Storage Texture View

设备 SHALL 验证 texture usage 支持 requested view kind，并拒绝设备不支持的格式与用量组合。

#### Scenario: 非法 Storage 格式

- **WHEN** 使用 RGBA8 sRGB 或 D32Float 请求 Storage Texture View
- **THEN** 返回 Unsupported 且不写入任何绑定

### Requirement: Constant 和 Storage Buffer View

设备 SHALL 校验 Buffer View 的用量、对齐、设备最大范围与边界。

#### Scenario: 超出缓冲区

- **WHEN** 对 256 字节 Buffer 创建 offset=240、size=32 的视图
- **THEN** 返回 OutOfRange，Buffer 保持可使用

### Requirement: 视图所有权

资源视图 SHALL 绑定到创建设备，并保持所引用的后端资源存活至视图释放。

#### Scenario: 释放 Buffer 后继续持有视图

- **WHEN** 应用释放 Buffer 的 wrapper，再释放一个有效 Constant View
- **THEN** 记录的资源到视图释放才销毁；外部设备拒绝使用该视图
