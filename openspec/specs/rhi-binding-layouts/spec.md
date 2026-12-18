# rhi-binding-layouts Specification

## Purpose

绑定布局由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 绑定槽描述

设备 SHALL 创建包含 binding number、kind、count、stage mask 和 dynamic 属性的布局并校验条目。

#### Scenario: 重复槽或非法 dynamic

- **WHEN** 同一 set 重复 binding 3，或将 dynamic 设置在 sampler 上
- **THEN** 返回 InvalidArgument

### Requirement: 布局顺序和兼容性

pipeline SHALL 按 set index 使用有序布局列表，同一布局中按 binding index 确定遍历顺序。

#### Scenario: 输入顺序不同

- **WHEN** 创建槽 {5,1} 和 {1,5} 的同内容布局
- **THEN** 得到相同结构签名，dynamic slot 访问顺序为 1、5

### Requirement: 管线布局创建

Vulkan MUST 将 set 布局和 push constant 范围构造成 pipeline layout，并保留空布局入口。

#### Scenario: 空与非空布局

- **WHEN** 分别创建 MVP 空布局 pipeline 和含一个常量槽的 pipeline
- **THEN** 两种 pipeline 均可创建，外部布局 wrapper 释放后 pipeline 仍有效
