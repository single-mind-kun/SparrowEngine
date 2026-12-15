#include <Sparrow/RHI/Handle.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

#include <utility>

namespace {
struct BufferTag {};
}  // namespace

SP_TEST(handle_tracks_invalid_value) {
    sparrow::rhi::Handle<BufferTag> h{7};
    SP_CHECK(h.IsValid());
    auto moved = std::move(h);
    SP_CHECK(moved.IsValid() && !h.IsValid());
}

SP_TEST(handle_default_is_invalid) {
    sparrow::rhi::Handle<BufferTag> h;
    SP_CHECK(!h.IsValid() && h.Value() == 0);
}

SP_TEST(device_rejects_invalid_child_handle) {
    sparrow::test::FakeDevice d;
    auto r = d.Validate(sparrow::rhi::Handle<BufferTag>{});
    SP_CHECK(!r && r.ErrorValue().code == sparrow::ErrorCode::InvalidHandle);
}

SP_TEST(device_accepts_valid_handle) {
    sparrow::test::FakeDevice d;
    auto r = d.Validate(sparrow::rhi::Handle<BufferTag>{5});
    SP_CHECK(r);
}
