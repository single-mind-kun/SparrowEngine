# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现显式状态转换并加入「子资源独立」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"`，检查只改变 mip 1；错误 before 或越界范围返回错误且整批无副作用。
- [ ] 1.2 实现提交状态事务并加入「录制后提交失败」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"`，检查全局状态保持原值，重试成功后发布新状态。
- [ ] 1.3 实现呈现与上传迁移并加入「交换图像首次使用与再次使用」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.resource-barriers$"`，检查首次从 Undefined、再次从 Present 开始，resize 后新图像重新初始化，无 Validation error。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-09-add-rhi-resource-barriers --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
