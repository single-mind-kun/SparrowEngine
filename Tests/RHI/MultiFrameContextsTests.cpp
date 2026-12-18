#include <Sparrow/Renderer/Renderer.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

#include <algorithm>

namespace {

using namespace sparrow;
using namespace sparrow::renderer;
using namespace sparrow::rhi;

class FrameDevice : public test::FakeDevice {
public:
    Result<std::unique_ptr<IFence>> CreateFence() override {
        auto fence = std::make_unique<test::FakeFence>(OwnerId());
        fences.push_back(fence.get());
        return std::unique_ptr<IFence>(std::move(fence));
    }

    std::vector<test::FakeFence*> fences;
};

FrameToken Begin(Renderer& renderer) {
    return std::move(renderer.BeginFrame().Value().token).value();
}

void Render(Renderer& renderer) {
    auto token = Begin(renderer);
    SP_CHECK(renderer.EndFrame(std::move(token), nullptr).Value() == FrameStatus::Rendered);
}

}  // namespace

SP_TEST(renderer_waits_only_for_the_wrapping_slot) {
    FrameDevice device;
    test::FakeSwapchain swapchain(device.OwnerId(), 3);
    auto graphics = device.CreateQueue();
    auto renderer = Renderer::Create(&swapchain, &device, graphics.get(), {3}).Value();
    SP_CHECK(device.fences.size() == 3);
    for (int frame = 0; frame < 3; ++frame) {
        Render(*renderer);
    }
    SP_CHECK(std::all_of(device.fences.begin(), device.fences.end(), [](const auto* fence) { return fence->waitCalls == 0; }));

    auto fourth = Begin(*renderer);
    SP_CHECK(device.fences[0]->waitCalls == 1 && device.fences[0]->resetCalls == 0);
    SP_CHECK(device.fences[1]->waitCalls == 0 && device.fences[2]->waitCalls == 0);
    SP_CHECK(renderer->EndFrame(std::move(fourth), nullptr));
    SP_CHECK(device.fences[0]->resetCalls == 1 && graphics->waitIdleCalls == 0);
}

SP_TEST(renderer_presents_with_image_specific_semaphores_and_drains_on_recreate) {
    FrameDevice device;
    auto swapchain = std::make_unique<test::FakeSwapchain>(device.OwnerId(), 3);
    auto graphics = device.CreateQueue();
    auto present = device.CreateQueue();
    auto renderer = Renderer::Create(swapchain.get(), &device, graphics.get(), {}, present.get()).Value();
    SP_CHECK(device.fences.size() == 2);

    for (const auto image : {2u, 0u, 1u, 2u}) {
        swapchain->acquireIndex = image;
        Render(*renderer);
    }
    SP_CHECK(present->presentedImages == std::vector<std::uint32_t>{2, 0, 1, 2});
    const auto& waits = present->presentWaits;
    SP_CHECK(waits == graphics->submitSignals && waits[0] == waits[3]);
    SP_CHECK(waits[0] != waits[1] && waits[0] != waits[2] && waits[1] != waits[2]);
    SP_CHECK(graphics->waitIdleCalls == 0 && present->waitIdleCalls == 0);

    renderer->SetSwapchainFactory([&](const SwapchainDesc&) -> Result<ISwapchain*> {
        SP_CHECK(graphics->waitIdleCalls == 1 && present->waitIdleCalls == 1);
        swapchain = std::make_unique<test::FakeSwapchain>(device.OwnerId(), 2);
        return swapchain.get();
    });
    renderer->OnFramebufferExtent({1280, 720});
    SP_CHECK(renderer->Recreate());
    Render(*renderer);
    SP_CHECK(waits.size() == 5 && waits[4] != waits[0] && waits[4] != waits[1] && waits[4] != waits[2]);
}

SP_TEST(frame_completion_wait_timeout_does_not_reset_or_release_resources) {
    FrameDevice device;
    test::FakeSwapchain swapchain(device.OwnerId());
    auto graphics = device.CreateQueue();
    graphics->signalOnSubmit = false;
    auto renderer = Renderer::Create(&swapchain, &device, graphics.get(), {1}).Value();
    auto token = Begin(*renderer);
    auto payload = std::make_shared<int>(2);
    const std::weak_ptr<int> retained = payload;
    SP_CHECK(renderer->RetainForFrame(token, payload));
    payload.reset();
    SP_CHECK(renderer->EndFrame(std::move(token), nullptr));

    SP_CHECK(!renderer->BeginFrame());
    SP_CHECK(!retained.expired() && device.fences[0]->resetCalls == 0);
    const auto stale = renderer->RetainForFrame(token, std::make_shared<int>(3));
    SP_CHECK(!stale && stale.ErrorValue().code == ErrorCode::InvalidFrameState);

    device.fences[0]->Signal();
    auto retry = Begin(*renderer);
    SP_CHECK(retained.expired() && device.fences[0]->resetCalls == 0);
    graphics->signalOnSubmit = true;
    SP_CHECK(renderer->EndFrame(std::move(retry), nullptr));
    SP_CHECK(device.fences[0]->waitCalls == 2 && device.fences[0]->resetCalls == 1);
}

SP_TEST(renderer_rejects_invalid_configuration_and_abandons_failed_submit_safely) {
    FrameDevice device;
    test::FakeSwapchain swapchain(device.OwnerId());
    auto graphics = device.CreateQueue();
    auto invalid = Renderer::Create(&swapchain, &device, graphics.get(), {4});
    SP_CHECK(!invalid && invalid.ErrorValue().code == ErrorCode::InvalidArgument && device.fences.empty());
    auto renderer = Renderer::Create(&swapchain, &device, graphics.get(), {1}).Value();
    auto token = Begin(*renderer);
    graphics->submitResult = Error{ErrorCode::BackendFailure, "injected submit failure"};
    SP_CHECK(!renderer->EndFrame(std::move(token), nullptr));
    SP_CHECK(!token.IsValid() && renderer->State() == RendererState::Failed && device.fences[0]->waitCalls == 0);
    graphics->submitResult = {};
    renderer.reset();
    SP_CHECK(graphics->waitOnlySubmissions == 1 && graphics->waitIdleCalls == 1);
}
