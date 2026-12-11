# Tasks

## 1. 自动化测试分层

- [ ] 1.1 统一 CTest 的 `unit`、`contract`、`architecture`、`integration`、`gpu` 标签，验证默认 CPU 测试不要求显示器或 Vulkan 驱动
- [ ] 1.2 添加公共头独立编译、模块依赖扫描和应用层 Backend 泄漏检查，并用故意违规 fixture 证明门禁会失败

## 2. GPU Smoke 与 Validation

- [ ] 2.1 为 Sandbox 添加 `--frames N` 和确定性退出码，增加超时保护测试，验证 1 帧、300 帧和初始化失败路径
- [ ] 2.2 将 Vulkan Validation error 计数接入测试结果，注入已知错误验证非零退出，并确认正常 MVP 路径为零错误

## 3. 阶段验证入口

- [ ] 3.1 添加聚合验证脚本/文档，按 Debug/Release 配置、CPU suite、GPU smoke、resize smoke 和安装前检查顺序执行并保留失败诊断
- [ ] 3.2 在干净构建目录运行完整验证矩阵，记录结果并完成 OpenSpec strict validation
