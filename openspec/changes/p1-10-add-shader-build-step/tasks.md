# Tasks

## 1. Shader 源码与编译器

- [ ] 1.1 添加 MVP Vertex/Fragment GLSL 和语法失败 fixture，验证输入 stage 与顶点布局约定
- [ ] 1.2 实现 CMake `glslc` 查找和缺失工具诊断，验证禁用/移除工具时配置明确失败

## 2. 增量构建

- [ ] 2.1 实现每 Shader 的 custom command 和 `sparrow_shaders` target，验证有效源码生成非空 SPIR-V
- [ ] 2.2 验证无变化重复构建不重编译、修改单个源码只重建对应产物、语法错误使构建失败并报告行号

## 3. 运行时资源布局

- [ ] 3.1 把 SPIR-V 复制到 Debug/Release 约定 assets 目录并以相对路径暴露，验证两种配置均不依赖源码绝对路径
- [ ] 3.2 运行 Shader 构建测试、Debug/Release 构建和 OpenSpec strict validation
