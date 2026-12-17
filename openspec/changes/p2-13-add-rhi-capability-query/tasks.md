# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现能力和限制并加入「已报告但未启用的特性」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"`，检查Adapter 可以报告候选，逻辑设备查询给出 false。
- [ ] 1.2 实现格式能力并加入「同格式区分用途」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"`，检查在支持采样的设备上 sampled 返回可用，storage 返回不可用；未知格式返回 Unsupported。
- [ ] 1.3 实现查询与创建一致并加入「设备限制变化」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.capability-query$"`，检查两个校验入口都应用注入限制；查询过程中不创建 GPU 对象。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-13-add-rhi-capability-query --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
