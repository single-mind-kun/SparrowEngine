# Tasks

## 1. 安装布局

- [ ] 1.1 使用 GNUInstallDirs 为公共头、库、运行时、Shader 和许可证定义 install/export 规则，并以安装树结构测试驱动实现
- [ ] 1.2 验证安装后的公共 CMake target 可被最小 consumer 工程 `find_package`、编译和链接，且不暴露私有 Backend 依赖

## 2. 运行时资源与打包

- [ ] 2.1 实现相对可执行文件的资产根目录解析，测试从安装目录启动成功以及缺失 Shader 时返回带路径的明确诊断
- [ ] 2.2 配置 CPack ZIP、版本和配置 Preset，验证 Debug/Release 选择规则与包内目录一致

## 3. 可部署验收

- [ ] 3.1 在干净临时目录执行 install、package、解压和 Sandbox 固定帧 smoke，验证产物不依赖源码树或构建树绝对路径
- [ ] 3.2 运行 Phase 1 完整验证矩阵、检查包清单和 OpenSpec strict validation，记录最终可部署基线
