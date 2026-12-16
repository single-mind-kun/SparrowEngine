#include <Sparrow/Renderer/Renderer.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

#include <cstddef>
#include <cstring>
#include <memory>
#include <vector>

namespace {

class FakeAssetReader : public sparrow::renderer::IAssetReader {
public:
    sparrow::Result<std::vector<std::byte>> Read(const char*) override {
        std::uint32_t magic = 0x07230203u;
        std::vector<std::byte> code(4);
        std::memcpy(code.data(), &magic, 4);
        return code;
    }
};

struct Fixture {
    sparrow::test::FakeDevice device;
    std::unique_ptr<sparrow::test::FakeSwapchain> swapchain = std::make_unique<sparrow::test::FakeSwapchain>();
    std::unique_ptr<sparrow::test::FakeQueue> queue = device.CreateQueue();
    sparrow::renderer::Renderer renderer{swapchain.get(), &device, queue.get()};

    Fixture() {
        renderer.SetSwapchainFactory([this](const sparrow::rhi::SwapchainDesc& desc) -> sparrow::Result<sparrow::rhi::ISwapchain*> {
            swapchain = std::make_unique<sparrow::test::FakeSwapchain>();
            swapchain->description = desc;
            swapchain->extent = desc.extent;
            return swapchain.get();
        });
        FakeAssetReader assets;
        renderer.InitializeMvpTriangle(assets);
    }
};

}  // namespace

SP_TEST(nonzero_extent_sets_recreate_pending) {
    Fixture fx;
    fx.renderer.OnFramebufferExtent({1280, 720});
    SP_CHECK(fx.renderer.State() == sparrow::renderer::RendererState::RecreatePending);
    SP_CHECK(fx.renderer.PendingExtent() == sparrow::rhi::Extent2D{1280, 720});
}

SP_TEST(zero_extent_pauses_without_gpu_work) {
    Fixture fx;
    fx.renderer.OnFramebufferExtent({0, 0});
    SP_CHECK(fx.renderer.State() == sparrow::renderer::RendererState::PausedZeroExtent);
    auto status = fx.renderer.RenderFrame();
    SP_CHECK(status && status.Value() == sparrow::renderer::FrameStatus::Paused);
    SP_CHECK(fx.renderer.RecreateCount() == 0);
}

SP_TEST(nonzero_extent_resumes_through_one_recreate) {
    Fixture fx;
    fx.renderer.OnFramebufferExtent({0, 0});
    fx.renderer.OnFramebufferExtent({800, 600});
    SP_CHECK(fx.renderer.State() == sparrow::renderer::RendererState::RecreatePending);
    auto status = fx.renderer.RenderFrame();
    SP_CHECK(status && status.Value() == sparrow::renderer::FrameStatus::Rendered);
    SP_CHECK(fx.renderer.RecreateCount() == 1);
}
