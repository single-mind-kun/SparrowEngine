// 公共头独立编译探针：只包含 Platform 窗口契约公共头，不链接 GLFW/Vulkan。
#include <Sparrow/Platform/IWindow.h>
#include <Sparrow/Platform/WindowFactory.h>

#include <type_traits>

static_assert(!std::is_copy_constructible_v<sparrow::platform::IWindow>);

namespace {
void Consume(sparrow::platform::IWindow& w) {
    w.PollEvents();
    (void)w.ShouldClose();
    (void)w.ClientExtent();
    (void)w.FramebufferExtent();
    (void)w.NativeHandle();
    for (auto&& event : w.DrainEvents()) {
        (void)event;
    }
}
}  // namespace

int main() {
    return 0;
}
