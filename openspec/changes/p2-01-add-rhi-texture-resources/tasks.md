# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现纹理描述符并加入「越界或不一致的维度」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"`，检查返回 InvalidArgument，Fake 与 Vulkan 不分配对象。
- [ ] 1.2 实现图像视图描述符并加入「子资源范围错误」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"`，检查返回 OutOfRange 或 InvalidArgument，保持纹理有效。
- [ ] 1.3 实现创建和回收并加入「视图有效期」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.texture-resources$"`，检查视图保持其图像有效，最终依序销毁；失败路径回收已经分配的图像与内存。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-01-add-rhi-texture-resources --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
