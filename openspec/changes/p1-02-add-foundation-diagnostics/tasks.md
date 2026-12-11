# Tasks

## 1. Foundation 边界与错误模型

- [x] 1.1 创建 `sparrow_foundation` target、Public/Private 目录和公共头独立编译测试，验证只链接 STL 即可构建
- [x] 1.2 以失败测试先行实现 Error/ErrorCode 和 `Result<T>`/无值 Result，验证成功、错误、移动值和错误上下文用例

## 2. 日志与断言

- [x] 2.1 以 Fake Sink 测试先行实现 LogLevel、源位置、格式化日志和级别过滤，验证 Public API 不出现 spdlog 类型
- [x] 2.2 实现 Debug 断言、不可达入口和 Release 无副作用约束，并用 death test/编译测试验证策略

## 3. 迁移与门禁

- [ ] 3.1 把现有 `SpLog` 实现和调用迁移到 Foundation facade，保留兼容宏并验证 Platform/Core/Sandbox 全部构建
- [ ] 3.2 运行 Foundation 单元测试、公共头泄漏扫描、Debug/Release 构建和 OpenSpec strict validation，确认全部通过
