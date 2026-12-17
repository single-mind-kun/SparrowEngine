# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现命令标签并加入「标签嵌套错误」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"`，检查返回 InvalidState；调用方可补齐后 End。
- [ ] 1.2 实现对象名称并加入「命名外部设备对象」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"`，检查返回 InvalidHandle，未调用后端 API。
- [ ] 1.3 实现可选扩展回退并加入「扩展关闭」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.debug-markers$"`，检查绘制成功，Vulkan debug-utils 调用数为零。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-14-add-rhi-debug-markers --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
