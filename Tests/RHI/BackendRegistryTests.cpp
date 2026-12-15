#include <Sparrow/RHI/BackendRegistry.h>

#include "../Fakes/RHI/FakeBackend.h"
#include "../TestSupport/TestHarness.h"

SP_TEST(unregistered_backend_is_unsupported) {
    sparrow::rhi::BackendRegistry r;
    auto result = r.Create({sparrow::rhi::GraphicsBackend::Vulkan, false});
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::UnsupportedBackend);
}

SP_TEST(registered_backend_returns_unique_owner) {
    sparrow::rhi::BackendRegistry r;
    auto reg = r.Register(sparrow::rhi::GraphicsBackend::Fake, &sparrow::test::CreateFakeBackend);
    SP_CHECK(reg);
    auto result = r.Create({sparrow::rhi::GraphicsBackend::Fake, false});
    SP_CHECK(result);
}

SP_TEST(duplicate_registration_is_invalid_state) {
    sparrow::rhi::BackendRegistry r;
    SP_CHECK(r.Register(sparrow::rhi::GraphicsBackend::Fake, &sparrow::test::CreateFakeBackend));
    auto dup = r.Register(sparrow::rhi::GraphicsBackend::Fake, &sparrow::test::CreateFakeBackend);
    SP_CHECK(!dup && dup.ErrorValue().code == sparrow::ErrorCode::InvalidState);
}

SP_TEST(null_factory_registration_is_invalid_argument) {
    sparrow::rhi::BackendRegistry r;
    auto reg = r.Register(sparrow::rhi::GraphicsBackend::Fake, nullptr);
    SP_CHECK(!reg && reg.ErrorValue().code == sparrow::ErrorCode::InvalidArgument);
}
