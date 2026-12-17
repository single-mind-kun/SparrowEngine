# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现资源集创建并加入「缺少数组项或混入外部设备」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"`，检查返回 InvalidArgument 或 InvalidHandle，原生 descriptor 更新次数为零。
- [ ] 1.2 实现绑定与动态偏移并加入「偏移不对齐」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"`，检查返回 InvalidArgument 或 OutOfRange，保留原绑定。
- [ ] 1.3 实现Descriptor Pool 生命周期并加入「Pool 用尽后再次分配」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-bindings$"`，检查新分配正常，旧 descriptor 仍可完成提交；完成并 Reset 后才返还分配。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Bindings` 和 `openspec.cmd validate p2-06-add-rhi-resource-bindings --strict --no-interactive`，在提交记录关联门禁结果。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
