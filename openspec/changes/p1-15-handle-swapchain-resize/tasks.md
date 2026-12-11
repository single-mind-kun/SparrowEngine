# Tasks

## 1. Resize 状态机

- [ ] 1.1 以 Fake RHI 测试先行扩展 Renderer resize 状态，覆盖 framebuffer resize、Acquire/Present OutOfDate 和 Suboptimal 的合并与去重
- [ ] 1.2 将 Platform framebuffer-size 事件接入 Renderer，验证事件只提交新 extent，不把 GLFW 或 Vulkan 类型泄漏到公共接口

## 2. 暂停与重建

- [ ] 2.1 实现零 extent 暂停，测试最小化期间不 Acquire、不 Submit、不忙等，并在恢复非零 extent 后继续渲染
- [ ] 2.2 实现 Device WaitIdle 后的 Swapchain/ImageView 安全重建，验证旧资源逆序释放且新 extent 生效
- [ ] 2.3 在 Swapchain format 改变时重建依赖的 Graphics Pipeline，故障注入验证重建失败可诊断且 Renderer 保持可恢复状态

## 3. 交互验收

- [ ] 3.1 运行连续 resize、最小化、恢复和关闭 smoke，并完成 Fake tests、Debug/Release、Validation 零错误与 OpenSpec strict validation
