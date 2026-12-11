# Tasks

## 1. GLFW Runtime

- [ ] 1.1 以初始化成功/失败和首末窗口测试先行实现共享 GLFW runtime，验证失败不遗留部分状态
- [ ] 1.2 实现 `GLFW_NO_API` 窗口创建和 RAII 销毁，验证创建/销毁不触发图形 API 初始化

## 2. 事件与原生句柄

- [ ] 2.1 注册 close、window size、framebuffer size 回调并转换为 PlatformEvent，验证缓存值和事件内容一致
- [ ] 2.2 实现 Windows NativeWindowHandle 提取，验证返回非空 Win32 句柄且 Public 不包含 GLFW 类型

## 3. 工厂与集成

- [ ] 3.1 把 WindowFactory 的 GLFW 选择接入 Platform，迁移旧 `SpGLFWwindow` 调用并验证 Sandbox 可构建
- [ ] 3.2 运行 CPU contract tests 和本机创建/轮询/销毁窗口 smoke test，确认无 GPU 对象、Debug/Release 均通过
