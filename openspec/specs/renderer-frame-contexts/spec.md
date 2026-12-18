# renderer-frame-contexts Specification

## Purpose

多帧上下文由公共 RHI 与具体实现协作提供。通过 Fake 的确定性测试与 Vulkan 验收检查双方在有效输入、结构化错误和对象生命周期上的行为。

## Requirements

### Requirement: 可配置 frame slots

Renderer SHALL 支持 1–3 个 frame slots，默认 2，并为每个 slot 管理 command、fence 和 acquire semaphore。

#### Scenario: 三帧回绕

- **WHEN** 配置 3 个 slots，连续成功提交第四帧
- **THEN** 第四帧先等待并回收 slot 0；其它 slot 不被提前重置

### Requirement: 每图像呈现同步

Renderer MUST 按 swapchain image 保存 render-finished semaphore 并在安全重建后重置其集合。

#### Scenario: 帧索引与交换图像不等

- **WHEN** 两个 frame slots 和三个 swapchain images 以 2、0、1、2 的顺序 Acquire
- **THEN** 呈现信号按图像 2、0、1、2 选择；resize 后使用新集合且旧呈现已完成

### Requirement: 延迟回收与失败

Renderer SHALL 在关联 fence 完成后才释放 slot 资源，帧中断仍保持有效的恢复或关闭路径。

#### Scenario: 等待超时

- **WHEN** 复用前 fence 等待超时后重试
- **THEN** 首次不回收不重置，成功等待后只释放一次；过期 token 仍返回 InvalidFrameState
