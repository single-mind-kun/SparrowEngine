# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现分配策略并加入「GPU-only 访问」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"`，检查创建成功，Upload 返回 Unsupported；原有 CpuToGpu Buffer 正常上传。
- [ ] 1.2 实现映射与 Flush并加入「写入非 coherent 内存」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"`，检查Flush 覆盖整段写入，失败返回结构化错误，映射在两条路径上均释放。
- [ ] 1.3 实现分配失败与销毁并加入「注入分配失败」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.gpu-memory-allocator$"`，检查调用方收到 BackendFailure，资源计数归零，allocator 的销毁早于 device。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Compile` 和 `openspec.cmd validate p2-07-add-gpu-memory-allocator --strict --no-interactive`，在提交记录关联门禁结果。累计回归由后续关键节点覆盖。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
