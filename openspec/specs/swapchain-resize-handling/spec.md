# swapchain-resize-handling Specification

## Purpose

定义窗口 framebuffer 尺寸变化、最小化和 Swapchain 失效时的暂停与安全重建行为，使三角形渲染能够持续恢复。

## Requirements

### Requirement: Resize 触发重建
Renderer SHALL 在 framebuffer 尺寸变化或 Acquire/Present 报告失效时标记 Swapchain 需要重建。

#### Scenario: Framebuffer resize 事件
- **WHEN** Platform 报告非零的新 framebuffer 尺寸
- **THEN** Renderer 在下一安全同步点使用新尺寸重建 Swapchain

#### Scenario: Acquire OutOfDate
- **WHEN** Acquire 返回 OutOfDate
- **THEN** 当前帧停止绘制并进入待重建状态

### Requirement: 零尺寸暂停
Renderer MUST 在 framebuffer 宽度或高度为零时暂停 Acquire、Submit 和 Present，且不忙循环创建 Swapchain。

#### Scenario: 窗口最小化
- **WHEN** framebuffer 尺寸变为零
- **THEN** Renderer 返回 Paused，等待窗口事件且不提交 GPU 工作

#### Scenario: 窗口恢复
- **WHEN** 暂停后 framebuffer 恢复为非零尺寸
- **THEN** Renderer 重建 Swapchain 并恢复正常帧循环

### Requirement: 安全重建顺序
Swapchain 重建 MUST 等待相关 in-flight 工作完成，并在销毁旧视图和 Swapchain 后创建新资源。

#### Scenario: 有未完成帧时 resize
- **WHEN** resize 发生且旧 Swapchain 图像仍被已提交帧使用
- **THEN** Renderer 在释放旧资源前完成必要同步

### Requirement: 重建后继续渲染
成功重建 Swapchain 后，Renderer SHALL 使用新的 extent 和 format 继续呈现三角形。

#### Scenario: Resize 后首帧
- **WHEN** Swapchain 使用新尺寸重建成功
- **THEN** 下一可呈现帧绘制三角形且不使用旧图像或旧视图
