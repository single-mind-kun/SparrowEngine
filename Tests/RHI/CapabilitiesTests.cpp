#include "../Fakes/RHI/FakeBackend.h"
#include "../TestSupport/TestHarness.h"

SP_TEST(fake_adapter_reports_configured_capabilities) {
    sparrow::test::FakeBackendConfig config;
    config.adapterName = "Fake GPU";
    config.dynamicRendering = true;
    sparrow::test::FakeBackend backend(config);
    auto adapters = backend.EnumerateAdapters();
    SP_CHECK(adapters.size() == 1 && adapters[0].name == "Fake GPU");
    SP_CHECK(adapters[0].capabilities.dynamicRendering);
}

SP_TEST(fake_backend_rejects_unknown_adapter) {
    sparrow::test::FakeBackend backend;
    auto result = backend.CreateDevice(999);
    SP_CHECK(!result && result.ErrorValue().code == sparrow::ErrorCode::NotFound);
}
