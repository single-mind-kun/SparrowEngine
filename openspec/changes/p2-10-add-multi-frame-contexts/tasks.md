# Tasks

## 1. 实现与契约测试

- [ ] 1.1 实现可配置 frame slots并加入「三帧回绕」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"`，检查第四帧先等待并回收 slot 0；其它 slot 不被提前重置。
- [ ] 1.2 实现每图像呈现同步并加入「帧索引与交换图像不等」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"`，检查呈现信号按图像 2、0、1、2 选择；resize 后使用新集合且旧呈现已完成。
- [ ] 1.3 实现延迟回收与失败并加入「等待超时」用例。运行 `ctest --preset windows-msvc-debug -R "^rhi\.multi-frame-contexts$"`，检查首次不回收不重置，成功等待后只释放一次；过期 token 仍返回 InvalidFrameState。

## 2. 合并前验证

- [ ] 2.1 在功能分支执行 `powershell -ExecutionPolicy Bypass -File scripts/verify-phase2.ps1 -Stage Frames` 和 `openspec.cmd validate p2-10-add-multi-frame-contexts --strict --no-interactive`，在提交记录关联门禁结果。

## Workflow follow-up

- 通过本 change 的门禁后 review、同步主规格、归档并提交。
- 以 `--no-ff` 合并至当前 `develop` 并核对合并树，再创建下一个 change 分支。
