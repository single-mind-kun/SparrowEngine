# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现上传批次与范围并加入「无效行跨度」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"`，检查返回 InvalidArgument，未追加请求。
- [ ] 1.2 实现Staging 与批量提交并加入「批量上传」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"`，检查Fake 记录一次 submit，目标范围收到原始数据，ticket 在 fence 信号后可回收。
- [ ] 1.3 实现上传失败恢复并加入「提交失败后重试」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-upload-queue$"`，检查失败时批次仍可重试且未发布 ticket；成功后仅释放一次 staging。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-08-add-resource-upload-queue --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
