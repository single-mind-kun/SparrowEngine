#include "GlfwRuntime.h"

#include <mutex>

namespace sparrow::platform {
namespace {

struct RuntimeState {
    std::mutex mutex;
    int refCount = 0;
    bool initialized = false;
};

RuntimeState& State() {
    static RuntimeState state;
    return state;
}

void Release(IGlfwApi& api) {
    auto& state = State();
    std::lock_guard<std::mutex> lock(state.mutex);
    --state.refCount;
    if (state.refCount == 0 && state.initialized) {
        api.Terminate();
        state.initialized = false;
    }
}

}  // namespace

sparrow::Result<GlfwRuntime::Token> GlfwRuntime::Acquire(IGlfwApi& api) {
    auto& state = State();
    std::lock_guard<std::mutex> lock(state.mutex);
    if (state.refCount == 0) {
        if (!api.Init()) {
            return sparrow::Error{sparrow::ErrorCode::BackendFailure, "glfw init failed"}.WithContext("GlfwRuntime::Acquire");
        }
        state.initialized = true;
    }
    ++state.refCount;
    return Token{nullptr, [&api](void*) { Release(api); }};
}

}  // namespace sparrow::platform
