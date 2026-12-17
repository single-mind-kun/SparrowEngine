# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现颜色与深度描述并加入「离屏颜色和深度清除」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"`，检查两个附件都提交正确的 clear 参数，能成功结束渲染。
- [ ] 1.2 实现附件兼容性并加入「颜色或深度不匹配」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"`，检查返回 InvalidArgument 或 InvalidPipelineDescription，未记录不合法的原生命令。
- [ ] 1.3 实现保留现有绘制入口并加入「窗口与离屏共存」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.render-targets$"`，检查Sandbox 完成既定帧数，离屏清除无 Validation error。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Resources` 和 `openspec.cmd validate p2-03-add-rhi-render-targets --strict --no-interactive`，在提交记录关联门禁结果。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
