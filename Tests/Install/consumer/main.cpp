#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Renderer/Renderer.h>

// Minimal consumer: proves the installed package can be found, its public
// headers compile (including the vendored fmt pulled in by Log.h), and the
// exported `sparrow::renderer` target links through to foundation.
int main() {
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Info);
    const auto status = sparrow::renderer::FrameStatus::Rendered;
    return status == sparrow::renderer::FrameStatus::Rendered ? 0 : 1;
}
