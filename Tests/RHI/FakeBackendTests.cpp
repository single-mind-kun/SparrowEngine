#include "../Fakes/RHI/FakeBackend.h"
#include "../TestSupport/TestHarness.h"

#include <vector>

SP_TEST(fake_backend_records_lifecycle) {
    sparrow::test::FakeBackend b;
    {
        auto d = b.CreateDevice(b.DefaultAdapter());
        SP_CHECK(d);
    }
    SP_CHECK(b.Events() == std::vector<sparrow::test::FakeEvent>{"CreateDevice", "DestroyDevice"});
    SP_CHECK(b.LiveObjectCount() == 0);
}

SP_TEST(fake_backend_injects_failure_without_partial_object) {
    sparrow::test::FakeBackend b;
    b.FailNext(sparrow::test::FakeOperation::CreateDevice, sparrow::ErrorCode::BackendFailure);
    auto d = b.CreateDevice(b.DefaultAdapter());
    SP_CHECK(!d && b.LiveObjectCount() == 0);
}
