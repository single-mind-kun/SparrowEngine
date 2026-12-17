# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现池创建与记录并加入「无时间戳能力」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"`，检查返回 Unsupported，后端未创建 query pool。
- [ ] 1.2 实现结果读取并加入「提交尚未完成」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"`，检查状态为 NotReady，无阻塞；完成后可得到原始 ticks。
- [ ] 1.3 实现时间差转换并加入「低位回绕」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.timestamp-queries$"`，检查转换返回 20 ns；validBits=64 的实现无移位溢出。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-15-add-rhi-timestamp-queries --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
