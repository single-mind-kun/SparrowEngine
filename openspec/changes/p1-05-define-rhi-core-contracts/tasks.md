# Tasks

## 1. RHI 公共边界

- [ ] 1.1 创建 `sparrow_rhi` target、Backend/Device/Queue 核心描述符和公共头编译测试，验证不需要 Vulkan/GLFW SDK
- [ ] 1.2 定义强类型 Handle、不可复制所有权和无效 Handle 校验，以生命周期测试验证移动与销毁规则

## 2. 工厂与能力

- [ ] 2.1 以不支持后端测试先行实现 Backend 注册/工厂，验证未链接后端返回 UnsupportedBackend 且无部分对象
- [ ] 2.2 定义最小 Adapter/Device capability 查询和结构化错误，验证稳定字段及错误传播

## 3. Fake Backend

- [ ] 3.1 实现 Fake Backend 的对象图、调用记录和可配置故障注入，验证 CPU-only 生命周期和顺序断言
- [ ] 3.2 运行 RHI 单元测试、公共边界 Vulkan 标识扫描、Debug/Release 构建和 OpenSpec strict validation
