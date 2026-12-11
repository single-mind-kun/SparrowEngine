# Tasks

## 1. 设备适用性

- [ ] 1.1 以合成设备能力测试先行实现 Vulkan 1.3、swapchain、dynamicRendering、图形/呈现支持过滤和拒绝原因
- [ ] 1.2 实现确定性设备评分与稳定 tie-break，验证多候选输入总是选择相同满足条件设备

## 2. Queue 与 Logical Device

- [ ] 2.1 以共享/分离 Family 用例实现 Queue Family 选择和去重的 QueueCreateInfo 生成
- [ ] 2.2 创建 Logical Device、Graphics Queue 和 Present Queue RHI 包装，验证创建失败保留 Vulkan 错误上下文

## 3. 生命周期与集成

- [ ] 3.1 实现 Device/Queue 逆序销毁和关闭同步，验证销毁后 Queue 操作返回无效状态
- [ ] 3.2 运行本机设备选择/Queue 集成测试、Debug/Release 构建、Validation 检查和 OpenSpec strict validation
