# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现入口点反射并加入「确定性反射」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"`，检查返回按 set/binding、location 排序的数据及精确的 offset/size。
- [ ] 1.2 实现不支持与错误诊断并加入「非法输入」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"`，检查分别返回 InvalidShaderCode、NotFound 或 Unsupported，不产生部分 metadata。
- [ ] 1.3 实现管线声明一致性并加入「布局冲突」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.shader-reflection$"`，检查返回 InvalidPipelineDescription，错误包含 set、binding 或 location。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-12-add-shader-reflection --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
