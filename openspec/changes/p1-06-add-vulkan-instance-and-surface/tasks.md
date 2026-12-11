# Tasks

## 1. Vulkan Backend 基础

- [ ] 1.1 创建 `sparrow_backend_vulkan` target、RHI 工厂注册和原生对象私有边界，验证 RHI Public 仍可无 Vulkan 编译
- [ ] 1.2 以扩展/层枚举测试先行实现 Vulkan 1.3 Instance 创建和缺失项诊断，验证错误包含具体名称

## 2. 调试与 Surface

- [ ] 2.1 实现 Validation Layer、Debug Messenger 日志转发和错误计数，验证模拟回调的级别与文本
- [ ] 2.2 以无效句柄测试先行实现 Win32 NativeWindowHandle 到 Vulkan Surface 的创建和逆序销毁

## 3. 集成验证

- [ ] 3.1 运行无 Surface Instance 集成测试和 GLFW Surface smoke test，验证创建/销毁无 Validation error
- [ ] 3.2 运行 Backend 单元/集成测试、Debug/Release 构建、Vulkan 泄漏扫描和 OpenSpec strict validation
