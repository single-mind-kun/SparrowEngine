# Tasks

## 1. Shader Module

- [ ] 1.1 定义 ShaderStage/ShaderModuleDesc 并以空、未对齐、stage 错误用例驱动校验
- [ ] 1.2 实现 Fake/Vulkan Shader Module 创建和 RAII 销毁，验证创建后不依赖输入 SPIR-V 内存

## 2. Graphics Pipeline

- [ ] 2.1 定义 vertex layout、primitive、rasterization、dynamic state 和 color format 描述符，并以缺失 stage/重复 location 测试校验
- [ ] 2.2 实现空 Pipeline Layout 和 Vulkan 1.3 dynamic-rendering Graphics Pipeline 创建，验证 Swapchain format 正确传入
- [ ] 2.3 扩展 Command List 的 Begin/EndRendering、Pipeline/Vertex Buffer bind 和 Draw 记录，验证 Fake 调用顺序

## 3. 集成验证

- [ ] 3.1 创建并绑定 MVP Pipeline，运行 Fake/Vulkan 测试、Debug/Release 构建、Validation 检查和 OpenSpec strict validation
