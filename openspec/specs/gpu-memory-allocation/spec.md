# gpu-memory-allocation Specification

## Purpose

GPU 内存分配由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 分配策略

Vulkan Buffer 与 Texture SHALL 通过单个设备分配器按 host-visible 或 device-local 策略分配。

#### Scenario: GPU-only 访问

- **WHEN** 创建 GPU-only Buffer 后调用现有 Upload
- **THEN** 创建成功，Upload 返回 Unsupported；原有 CpuToGpu Buffer 正常上传

### Requirement: 映射与 Flush

CPU 写入 SHALL 仅对 host-visible allocation 发生，并处理非 coherent 可见性。

#### Scenario: 写入非 coherent 内存

- **WHEN** 对 host-visible 非 coherent buffer 写入非零 offset 的段
- **THEN** Flush 覆盖整段写入，失败返回结构化错误，映射在两条路径上均释放

### Requirement: 分配失败与销毁

分配器 MUST 在资源安全完成后回收 allocation 并先于 VkDevice 释放。

#### Scenario: 注入分配失败

- **WHEN** 分配器返回显存不足，然后正常关闭设备
- **THEN** 调用方收到 BackendFailure，资源计数归零，allocator 的销毁早于 device
