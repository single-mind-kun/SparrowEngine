#include <Sparrow/Platform/WindowBackend.h>
#include <Sparrow/Platform/WindowFactory.h>

#include "SpLog.h"

#include <cstdlib>

int main() {
    spe::SpLog::Init();
    SpLogInfo("Sparrow Engine Sandbox starting.");

    sparrow::platform::RegisterGlfwWindowBackend();
    auto window = sparrow::platform::WindowFactory::Create({{800, 600}, "SandBox", true});
    if (!window) {
        SpLogError("Failed to create window: {0}", window.ErrorValue().message);
        return EXIT_FAILURE;
    }

    while (!window.Value()->ShouldClose()) {
        window.Value()->PollEvents();
    }

    return EXIT_SUCCESS;
}
