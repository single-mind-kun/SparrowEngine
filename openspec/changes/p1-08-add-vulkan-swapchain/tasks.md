# Tasks

## 1. 配置选择

- [ ] 1.1 以 Surface capabilities 表格测试实现 format、present mode、extent 和 image count 的确定性选择
- [ ] 1.2 实现共享/分离 Queue Family 的 sharing mode 配置，验证生成参数符合设备 Queue 布局

## 2. Swapchain 资源

- [ ] 2.1 创建 Swapchain、查询实际交换图像并为每张图像创建 Image View，验证数量和格式一致
- [ ] 2.2 实现 Image View/Swapchain 逆序销毁和创建失败清理，验证无重复销毁和泄漏

## 3. Acquire 与 Present

- [ ] 3.1 以状态映射测试先行实现 Acquire 和 Present，将 Success/Suboptimal/OutOfDate/Error 转为 RHI 状态
- [ ] 3.2 运行窗口 Swapchain acquire/present smoke、Debug/Release 构建、Validation 检查和 OpenSpec strict validation
