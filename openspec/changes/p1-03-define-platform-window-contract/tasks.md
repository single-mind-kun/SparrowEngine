# Tasks

## 1. 公共窗口类型

- [ ] 1.1 以参数校验测试先行定义 WindowDesc、Extent、PlatformEvent 和 WindowError，验证零尺寸创建返回结构化错误
- [ ] 1.2 定义带平台标签的 NativeWindowHandle 和安全访问 API，验证空句柄与平台不匹配用例

## 2. 窗口契约与 Fake

- [ ] 2.1 定义 IWindow/WindowFactory 接口和唯一所有权，使用公共头独立编译测试验证无 GLFW/Vulkan include
- [ ] 2.2 实现 Fake Window 的事件注入、关闭状态和逻辑/framebuffer 尺寸缓存，验证事件顺序与查询一致

## 3. 兼容与验证

- [ ] 3.1 为现有调用提供临时适配并迁移可在无具体后端下编译的调用点，验证 Core 和 CPU 测试不链接 GLFW
- [ ] 3.2 运行 Platform contract 单元测试、后端泄漏扫描、Debug/Release 构建和 OpenSpec strict validation
