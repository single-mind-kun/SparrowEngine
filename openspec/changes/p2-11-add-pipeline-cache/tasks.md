# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现读取和兼容性并加入「缓存损坏或不匹配」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"`，检查用空缓存继续创建 pipeline，记录诊断。
- [ ] 1.2 实现创建和并发并加入「并行创建和保存」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"`，检查cache 访问受同一互斥保护，仍可返回可用 pipeline。
- [ ] 1.3 实现原子保存并加入「保存失败」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.pipeline-cache$"`，检查旧缓存可读，临时文件回收，诊断可定位路径。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-11-add-pipeline-cache --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
