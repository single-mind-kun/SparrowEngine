#pragma once

#include <Sparrow/Foundation/Result.h>

#include "GlfwApi.h"

#include <memory>

namespace sparrow::platform {

// 进程级共享 GLFW runtime：首窗初始化、末窗释放。
// Acquire 返回一个 RAII token，token 全部销毁后终止 GLFW。
class GlfwRuntime {
public:
    using Token = std::shared_ptr<void>;

    static sparrow::Result<Token> Acquire(IGlfwApi& api);
};

}  // namespace sparrow::platform
