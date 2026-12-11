# Tasks

## 1. Renderer 状态机

- [ ] 1.1 创建 `sparrow_renderer` target、FrameStatus、FrameToken 和 Renderer 接口，以 BeginFrame 重入测试驱动状态约束
- [ ] 1.2 实现固定两帧 FrameContext 和 generation 校验，验证 token 移动、消费和失效行为

## 2. 帧编排

- [ ] 2.1 使用 Fake RHI 实现并测试 Fence Wait、Acquire、Command Reset/Begin 的 BeginFrame 顺序
- [ ] 2.2 实现编码、Command End、Queue Submit 和 Present 的 EndFrame 顺序，验证同步对象连接正确
- [ ] 2.3 故障注入 Acquire/Begin/Submit/Present，验证 Rendered、Paused、NeedsRecreate、Error 和失败后状态一致

## 3. Vulkan 空帧

- [ ] 3.1 使用 Vulkan Backend 运行空 dynamic-rendering 帧 smoke，并完成 Fake tests、Debug/Release 构建、Validation 与 strict validation
