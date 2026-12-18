# Spec Delta

## MODIFIED Requirements

### Requirement: 每帧同步

Renderer SHALL 为使用中的帧上下文管理 fence 与图像可用 semaphore，并在复用前等待提交完成。渲染完成 semaphore MUST 按交换图像管理，仅在该图像重新获取或相应呈现队列已完成后安全复用。

#### Scenario: 复用帧上下文
- **WHEN** 帧索引回绕到仍关联前次提交的上下文
- **THEN** Renderer 在重置和复用资源前等待其 Fence 成功

#### Scenario: 乱序获取交换图像
- **WHEN** Acquire 返回的图像顺序与 slot 顺序不同
- **THEN** 每次 Present 使用当前图像专用的渲染完成 semaphore
