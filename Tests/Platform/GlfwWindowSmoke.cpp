#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

int main() {
    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{320, 240}, "glfw-smoke", false});
    if (!window) {
        return 2;
    }
    window.Value()->PollEvents();
    return 0;
}
