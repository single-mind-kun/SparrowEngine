#pragma once

namespace sparrow::platform {

// 注册本机窗口后端（具体实现位于 Platform Private，不在公共接口暴露类型）。
// 应用在组合根调用一次，之后 WindowFactory::Create 即可创建真实窗口。
void RegisterGlfwWindowBackend();

}  // namespace sparrow::platform
