#include "GLFW/GlfwWindow.h"

#include "../Fakes/Platform/FakeGlfwApi.h"
#include "../TestSupport/TestHarness.h"

#include <memory>
#include <variant>

namespace {

sparrow::platform::WindowDesc ValidDesc() {
    return {{800, 600}, "test", true};
}

std::unique_ptr<sparrow::platform::GlfwWindow> MakeWindow(sparrow::test::FakeGlfwApi& api) {
    return sparrow::platform::GlfwWindow::Create(api, ValidDesc()).Value();
}

}  // namespace

SP_TEST(glfw_window_requests_no_client_api) {
    sparrow::test::FakeGlfwApi api;
    auto window = sparrow::platform::GlfwWindow::Create(api, ValidDesc());
    SP_CHECK(api.Hint(GLFW_CLIENT_API) == GLFW_NO_API && window);
}

SP_TEST(glfw_window_failure_destroys_no_partial_window) {
    sparrow::test::FakeGlfwApi api;
    api.createWindowResult = nullptr;
    SP_CHECK(!sparrow::platform::GlfwWindow::Create(api, ValidDesc()));
    SP_CHECK(api.destroyCalls == 0);
}

SP_TEST(glfw_callbacks_update_cache_before_queueing) {
    sparrow::test::FakeGlfwApi api;
    auto w = MakeWindow(api);
    api.FireFramebufferSize(1280, 720);
    api.FireClose();
    auto events = w->DrainEvents();
    SP_CHECK(w->FramebufferExtent() == sparrow::platform::Extent{1280, 720});
    SP_CHECK(events.size() == 2 && std::holds_alternative<sparrow::platform::FramebufferResizeEvent>(events[0]));
    SP_CHECK(w->ShouldClose());
}

SP_TEST(glfw_window_returns_windows_native_handle) {
    sparrow::test::FakeGlfwApi api;
    api.win32Window = reinterpret_cast<void*>(0x22);
    auto w = MakeWindow(api);
    auto h = w->NativeHandle().AsWindows();
    SP_CHECK(h && h.Value().instance && h.Value().window == api.win32Window);
}
