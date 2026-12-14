#include <Sparrow/Platform/WindowTypes.h>

#include "../TestSupport/TestHarness.h"

#include <variant>

SP_TEST(window_desc_rejects_zero_width) {
    auto result = sparrow::platform::ValidateWindowDesc({{0, 600}, "Sandbox", true});
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}

SP_TEST(window_desc_rejects_zero_height) {
    auto result = sparrow::platform::ValidateWindowDesc({{800, 0}, "Sandbox", true});
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}

SP_TEST(window_desc_rejects_empty_title) {
    auto result = sparrow::platform::ValidateWindowDesc({{800, 600}, "", true});
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}

SP_TEST(window_desc_accepts_valid_descriptor) {
    auto result = sparrow::platform::ValidateWindowDesc({{800, 600}, "Sandbox", true});
    SP_CHECK(result);
}

SP_TEST(framebuffer_resize_is_value_event) {
    using namespace sparrow::platform;
    PlatformEvent e{FramebufferResizeEvent{{1280, 720}}};
    const auto& fb = std::get<FramebufferResizeEvent>(e);
    SP_CHECK(fb.extent.width == 1280);
    SP_CHECK(fb.extent.height == 720);
}
