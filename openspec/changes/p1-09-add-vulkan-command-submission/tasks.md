# Tasks

## 1. RHI 命令状态机

- [ ] 1.1 扩展 RHI Command List/Fence/Semaphore 接口，并用 Fake Backend 测试合法与非法状态转换
- [ ] 1.2 实现 QueueSubmitDesc 校验，验证未结束 Command List、无效同步对象和空提交的错误类别

## 2. Vulkan 实现

- [ ] 2.1 实现 Command Pool/primary Command Buffer 创建、Reset、Begin、End 和安全销毁，验证状态与原生调用一致
- [ ] 2.2 实现二进制 Semaphore、Fence Wait/Status/Reset 和 timeout 映射，验证成功与超时路径
- [ ] 2.3 实现 Graphics Queue Submit 和 Pending 回收规则，验证 Fence 完成前资源不会被重置或释放

## 3. 集成验证

- [ ] 3.1 提交最小空命令并等待 Fence，运行 Fake/Vulkan 契约测试、Validation 检查、Debug/Release 构建和 strict validation
