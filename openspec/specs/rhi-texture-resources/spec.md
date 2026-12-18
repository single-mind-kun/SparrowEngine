# rhi-texture-resources Specification

## Purpose

纹理与图像视图由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 纹理描述符

设备 SHALL 校验 2D、2D array、3D、cube 的 extent、layer、mip、格式和 usage。

#### Scenario: 越界或不一致的维度

- **WHEN** 创建六面 cube 时传入 5 层，或者 mip 数超过尺寸允许的最大值
- **THEN** 返回 InvalidArgument，Fake 与 Vulkan 不分配对象

### Requirement: 图像视图描述符

设备 SHALL 创建限定 mip、layer、aspect 的同格式图像视图并检查资源归属。

#### Scenario: 子资源范围错误

- **WHEN** 四层纹理的视图从第 3 层起覆盖 2 层，或对 D32Float 选择 color aspect
- **THEN** 返回 OutOfRange 或 InvalidArgument，保持纹理有效

### Requirement: 创建和回收

设备 SHALL 返回拥有型纹理和视图，后端创建失败时回收已经创建的对象。

#### Scenario: 视图有效期

- **WHEN** 先释放纹理 wrapper 再释放视图，或注入绑定显存失败
- **THEN** 视图保持其图像有效，最终依序销毁；失败路径回收已经分配的图像与内存
