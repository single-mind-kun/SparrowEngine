// Core 无 GLFW/Vulkan 链接探针：只包含 WindowFactory 并调用未注册工厂。
#include <Sparrow/Platform/WindowFactory.h>

#include <Sparrow/Foundation/Error.h>

int main() {
    auto result = sparrow::platform::WindowFactory::Create({{320, 240}, "contract-consumer", false});
    return (result || result.ErrorValue().code != sparrow::ErrorCode::Unsupported) ? 1 : 0;
}
