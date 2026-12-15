# vulkan-swapchain Specification

## Purpose

为窗口呈现建立 Vulkan Swapchain、交换图像和视图，并以统一状态向 Renderer 报告图像获取与呈现结果。

## Requirements

### Requirement: Swapchain 配置选择
Vulkan Backend SHALL 根据 Surface capabilities 选择支持的格式、颜色空间、present mode、extent 和 image count。

#### Scenario: 首选配置可用
- **WHEN** Surface 支持后端首选格式和 present mode
- **THEN** Swapchain 使用首选配置并把最终配置暴露给 Renderer

#### Scenario: 首选配置不可用
- **WHEN** Surface 不支持首选格式或 present mode
- **THEN** 后端选择支持的确定性回退配置而不是创建无效 Swapchain

### Requirement: 交换图像视图
Vulkan Backend MUST 为每个 Swapchain Image 创建匹配格式的 Image View，并保证数量与图像集合一致。

#### Scenario: Swapchain 创建成功
- **WHEN** Vulkan 返回 N 个交换图像
- **THEN** 后端创建 N 个有效 Image View 并通过后端无关引用暴露当前图像

### Requirement: 图像获取状态
Acquire 操作 SHALL 返回 Success、Suboptimal、OutOfDate 或 Error 等后端无关状态和有效时的图像索引。

#### Scenario: 获取可呈现图像
- **WHEN** Swapchain 有可用图像
- **THEN** Acquire 返回 Success 和范围内图像索引

#### Scenario: Swapchain 已失效
- **WHEN** Vulkan 报告 OutOfDate
- **THEN** Acquire 返回 OutOfDate 且不把图像索引标记为可用

### Requirement: 呈现状态
Present 操作 MUST 使用 Present Queue 和完成信号呈现当前图像，并把可恢复状态与致命错误区分返回。

#### Scenario: 正常呈现
- **WHEN** 当前图像已提交完成且 Swapchain 有效
- **THEN** Present 返回 Success

#### Scenario: 次优呈现
- **WHEN** Vulkan 报告 Suboptimal
- **THEN** Present 返回 Suboptimal，允许当前帧完成并提示后续重建
