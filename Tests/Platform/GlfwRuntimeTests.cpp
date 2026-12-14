#include "GLFW/GlfwRuntime.h"

#include "../Fakes/Platform/FakeGlfwApi.h"
#include "../TestSupport/TestHarness.h"

SP_TEST(glfw_runtime_initializes_once_and_terminates_last) {
    sparrow::test::FakeGlfwApi api;
    {
        auto a = sparrow::platform::GlfwRuntime::Acquire(api).Value();
        auto b = sparrow::platform::GlfwRuntime::Acquire(api).Value();
        SP_CHECK(api.initCalls == 1);
    }
    SP_CHECK(api.terminateCalls == 1);
}

SP_TEST(glfw_runtime_does_not_terminate_failed_init) {
    sparrow::test::FakeGlfwApi api;
    api.initResult = false;
    SP_CHECK(!sparrow::platform::GlfwRuntime::Acquire(api));
    SP_CHECK(api.terminateCalls == 0);
}
