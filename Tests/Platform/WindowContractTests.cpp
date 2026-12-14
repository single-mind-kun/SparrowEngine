#include <Sparrow/Platform/WindowFactory.h>
#include <Sparrow/Platform/WindowTypes.h>

#include "../Fakes/Platform/FakeWindow.h"
#include "../TestSupport/TestHarness.h"

#include <variant>

SP_TEST(fake_window_preserves_event_order_and_extent) {
    using namespace sparrow::platform;
    sparrow::test::FakeWindow w({{800, 600}, "test", true});
    w.Inject(FramebufferResizeEvent{{1024, 768}});
    w.Inject(CloseEvent{});
    auto events = w.DrainEvents();
    SP_CHECK(events.size() == 2 && w.FramebufferExtent() == Extent{1024, 768});
    SP_CHECK(w.ShouldClose());
}

SP_TEST(fake_window_resize_event_updates_logical_extent) {
    using namespace sparrow::platform;
    sparrow::test::FakeWindow w({{800, 600}, "test", true});
    w.Inject(WindowResizeEvent{{640, 480}});
    SP_CHECK(w.ClientExtent() == Extent{640, 480});
    auto events = w.DrainEvents();
    SP_CHECK(events.size() == 1 && std::holds_alternative<WindowResizeEvent>(events[0]));
}

SP_TEST(factory_returns_unsupported_when_no_backend_registered) {
    using namespace sparrow::platform;
    auto result = WindowFactory::Create({{800, 600}, "test", true});
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::Unsupported);
}

SP_TEST(factory_dispatches_to_registered_backend) {
    using namespace sparrow::platform;
    bool called = false;
    WindowFactory::Register([&called](const WindowDesc&) -> sparrow::Result<std::unique_ptr<IWindow>> {
        called = true;
        return std::unique_ptr<IWindow>(std::make_unique<sparrow::test::FakeWindow>(WindowDesc{{800, 600}, "test", true}));
    });
    auto result = WindowFactory::Create({{800, 600}, "test", true});
    SP_CHECK(called && result);
    SP_CHECK(result.Value()->FramebufferExtent() == Extent{800, 600});
    WindowFactory::Register(nullptr);
}
