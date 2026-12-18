# renderer-frame-lifecycle Specification

## Purpose

为 Renderer 定义可由 Fake RHI 验证的每帧 Acquire、记录、提交与 Present 顺序，并统一传播可恢复和致命状态。

## Requirements

### Requirement: 帧调用顺序
Renderer MUST 按等待前帧、Acquire、重置/记录命令、Submit、Present 的顺序执行一帧。

#### Scenario: 正常空帧
- **WHEN** Acquire、Submit 和 Present 都成功
- **THEN** Fake RHI 记录的调用顺序与规定顺序一致且帧计数增加一

#### Scenario: BeginFrame 重入
- **WHEN** 前一帧尚未 EndFrame 又调用 BeginFrame
- **THEN** Renderer 返回 InvalidFrameState 且不 Acquire 第二张图像

### Requirement: 每帧同步

Renderer SHALL 为使用中的帧上下文管理 fence 与图像可用 semaphore，并在复用前等待提交完成。渲染完成 semaphore MUST 按交换图像管理，仅在该图像重新获取或相应呈现队列已完成后安全复用。

#### Scenario: 复用帧上下文
- **WHEN** 帧索引回绕到仍关联前次提交的上下文
- **THEN** Renderer 在重置和复用资源前等待其 Fence 成功

#### Scenario: 乱序获取交换图像
- **WHEN** Acquire 返回的图像顺序与 slot 顺序不同
- **THEN** 每次 Present 使用当前图像专用的渲染完成 semaphore

### Requirement: 可恢复状态传播
Renderer MUST 把 Acquire/Present 的 OutOfDate、Suboptimal 和 Paused 状态与致命 Error 区分返回。

#### Scenario: Acquire OutOfDate
- **WHEN** Swapchain Acquire 返回 OutOfDate
- **THEN** Renderer 不记录或提交绘制命令，并返回 NeedsRecreate

#### Scenario: Present Suboptimal
- **WHEN** 当前帧已提交且 Present 返回 Suboptimal
- **THEN** Renderer 保留当前帧完成结果并返回 NeedsRecreate

### Requirement: 失败后状态一致
帧中途失败 MUST 不导致 Renderer 永久停留在记录中状态，也不得错误复用未完成同步对象。

#### Scenario: Command Begin 失败
- **WHEN** Acquire 成功但 Command List Begin 失败
- **THEN** Renderer 返回错误并恢复为可安全重试或关闭的状态
