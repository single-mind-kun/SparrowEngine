# Tasks

## 1. 实现与契约测试

- [x] 1.1 实现Sampled 和 Storage Texture View并加入「非法 Storage 格式」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"`，检查返回 Unsupported 且不写入任何绑定。
- [x] 1.2 实现Constant 和 Storage Buffer View并加入「超出缓冲区」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"`，检查返回 OutOfRange，Buffer 保持可使用。
- [x] 1.3 实现视图所有权并加入「释放 Buffer 后继续持有视图」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-views$"`，检查记录的资源到视图释放才销毁；外部设备拒绝使用该视图。

## 2. 合并前验证

- [x] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-04-add-rhi-resource-views --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
