# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现共享契约矩阵并加入「公共错误一致」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"`，检查都返回相同 ErrorCode 和无副作用的结果。
- [ ] 1.2 实现环境与能力区分并加入「能力或验证环境缺失」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"`，检查时间戳子用例标出因能力跳过；Validation Layer 缺失时验收返回失败。
- [ ] 1.3 实现阶段验证入口并加入「隔离安装消费者」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.conformance-fake$"`，检查SDK 公共边界检查和消费者通过，Debug GPU Validation error 为零，Release 发布包可运行。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Phase` 和 `openspec.cmd validate p2-16-add-rhi-conformance-suite --strict --no-interactive`，在提交记录关联门禁结果。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
