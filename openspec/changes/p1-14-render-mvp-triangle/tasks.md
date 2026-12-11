# Tasks

## 1. Triangle Pass 资源

- [ ] 1.1 添加 MVP 顶点/片元 Shader、三角形顶点数据与测试 fixture，验证位置和颜色布局符合 Pipeline 契约
- [ ] 1.2 以失败测试先行实现 `TrianglePass` 初始化，创建 Shader Module、Vertex Buffer 和 Graphics Pipeline，并验证任一步失败时已创建资源按逆序释放

## 2. 绘制与应用集成

- [ ] 2.1 使用 Fake RHI 测试驱动 Clear、BeginRendering、BindPipeline、BindVertexBuffer、Draw(3) 和 EndRendering 的固定录制顺序
- [ ] 2.2 重构 Sandbox 为 Platform、RHI、Renderer 和 TrianglePass 的 composition root，增加编译检查确保应用层不包含 Vulkan 头、不做 Backend downcast

## 3. MVP 验收

- [ ] 3.1 使用 Vulkan Backend 运行可见彩色三角形 smoke，验证固定帧运行、正常退出和资源无泄漏
- [ ] 3.2 完成 Fake tests、Debug/Release 构建、Vulkan Validation 零错误和 OpenSpec strict validation
