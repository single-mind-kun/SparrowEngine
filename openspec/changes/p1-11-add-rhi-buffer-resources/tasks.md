# Tasks

## 1. Buffer 契约

- [ ] 1.1 定义 BufferDesc、usage、MemoryAccess 和拥有型 Buffer，并以零大小/无效组合测试驱动公共校验
- [ ] 1.2 在 Fake Backend 实现字节存储、Upload 和销毁，验证成功上传、越界和销毁后访问

## 2. Vulkan Buffer

- [ ] 2.1 实现 VkBuffer 创建、memory requirements 和 HostVisible memory type 选择，验证无合适类型时结构化失败
- [ ] 2.2 实现内存绑定、Upload 和非 coherent flush 对齐，验证读回字节与输入一致且越界不部分写入
- [ ] 2.3 实现 Buffer/VkDeviceMemory 逆序销毁和 ResourceInUse/InvalidHandle 保护

## 3. 契约验证

- [ ] 3.1 对 Fake/Vulkan 运行同一 Buffer 契约用例，并完成 Debug/Release 构建、Validation 检查和 strict validation
