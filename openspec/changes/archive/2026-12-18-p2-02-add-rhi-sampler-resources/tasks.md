# Tasks

## 1. 实现与契约测试

- [x] 1.1 实现采样参数并加入「LOD 无效」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"`，检查返回 InvalidArgument，未创建 sampler。
- [x] 1.2 实现各向异性限制并加入「可选能力关闭」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"`，检查返回 Unsupported，普通采样仍可创建。
- [x] 1.3 实现采样器生命周期并加入「过滤和寻址独立」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.sampler-resources$"`，检查Vulkan 参数分别映射，销毁调用发生一次。

## 2. 合并前验证

- [x] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-02-add-rhi-sampler-resources --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
