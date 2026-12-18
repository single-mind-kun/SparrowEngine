# Tasks

## 1. 实现与契约测试

- [x] 1.1 实现绑定槽描述并加入「重复槽或非法 dynamic」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"`，检查返回 InvalidArgument。
- [x] 1.2 实现布局顺序和兼容性并加入「输入顺序不同」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"`，检查得到相同结构签名，dynamic slot 访问顺序为 1、5。
- [x] 1.3 实现管线布局创建并加入「空与非空布局」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.binding-layouts$"`，检查两种 pipeline 均可创建，外部布局 wrapper 释放后 pipeline 仍有效。

## 2. 合并前验证

- [x] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-05-add-rhi-binding-layouts --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
