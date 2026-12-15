#include <Sparrow/Renderer/Renderer.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

#include <type_traits>
#include <utility>

namespace {

struct Fixture {
    sparrow::test::FakeDevice device;
    sparrow::test::FakeSwapchain swapchain;
    std::unique_ptr<sparrow::test::FakeQueue> queue = device.CreateQueue();
    sparrow::renderer::Renderer renderer{&swapchain, &device, queue.get()};
};

}  // namespace

SP_TEST(renderer_rejects_begin_frame_reentry) {
    Fixture fx;
    auto first = fx.renderer.BeginFrame();
    SP_CHECK(first && first.Value().status == sparrow::renderer::FrameStatus::Ready && first.Value().token.has_value());
    auto second = fx.renderer.BeginFrame();
    SP_CHECK(!second && second.ErrorValue().code == sparrow::ErrorCode::InvalidFrameState);
}

SP_TEST(renderer_end_frame_renders) {
    Fixture fx;
    auto first = fx.renderer.BeginFrame().Value();
    auto token = std::move(first.token).value();
    auto status = fx.renderer.EndFrame(std::move(token), nullptr);
    SP_CHECK(status && status.Value() == sparrow::renderer::FrameStatus::Rendered);
    SP_CHECK(fx.renderer.FrameCount() == 1);
}

SP_TEST(renderer_acquire_out_of_date_returns_needs_recreate) {
    Fixture fx;
    fx.swapchain.acquireStatus = sparrow::rhi::AcquireStatus::OutOfDate;
    auto result = fx.renderer.BeginFrame();
    SP_CHECK(result && result.Value().status == sparrow::renderer::FrameStatus::NeedsRecreate && !result.Value().token);
}

SP_TEST(frame_token_is_move_only_and_single_use) {
    static_assert(!std::is_copy_constructible_v<sparrow::renderer::FrameToken>);
    Fixture fx;
    auto first = fx.renderer.BeginFrame().Value();
    auto token = std::move(first.token).value();
    auto moved = std::move(token);
    SP_CHECK(!token.IsValid() && moved.IsValid());
    auto status = fx.renderer.EndFrame(std::move(moved), nullptr);
    SP_CHECK(status && status.Value() == sparrow::renderer::FrameStatus::Rendered);
}

SP_TEST(stale_generation_is_rejected) {
    Fixture fx;
    auto first = fx.renderer.BeginFrame().Value();
    auto token = std::move(first.token).value();
    fx.renderer.EndFrame(std::move(token), nullptr);
    // Frame closed; calling EndFrame again with a stale token fails.
    sparrow::renderer::FrameToken stale;
    SP_CHECK(!fx.renderer.EndFrame(std::move(stale), nullptr));
}
