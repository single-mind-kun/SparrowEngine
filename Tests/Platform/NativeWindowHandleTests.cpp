#include <Sparrow/Platform/NativeWindowHandle.h>

#include "../TestSupport/TestHarness.h"

SP_TEST(native_handle_rejects_wrong_platform) {
    auto result = sparrow::platform::NativeWindowHandle::TryWindows(reinterpret_cast<void*>(1), reinterpret_cast<void*>(2));
    SP_CHECK(result);
    auto h = result.Value();
    SP_CHECK(h.Platform() == sparrow::platform::PlatformTag::Windows);
    SP_CHECK(!h.AsXcb());
}

SP_TEST(native_handle_rejects_null_windows_fields) {
    SP_CHECK(!sparrow::platform::NativeWindowHandle::TryWindows(nullptr, nullptr));
}

SP_TEST(native_handle_exposes_windows_fields) {
    auto result = sparrow::platform::NativeWindowHandle::TryWindows(reinterpret_cast<void*>(0x11), reinterpret_cast<void*>(0x22));
    SP_CHECK(result);
    auto h = result.Value();
    auto win = h.AsWindows();
    SP_CHECK(win && win.Value().instance == reinterpret_cast<void*>(0x11) && win.Value().window == reinterpret_cast<void*>(0x22));
}

SP_TEST(native_handle_default_is_unknown) {
    sparrow::platform::NativeWindowHandle h{};
    SP_CHECK(h.Platform() == sparrow::platform::PlatformTag::Unknown);
    SP_CHECK(!h.AsWindows());
}
