#include <Sparrow/RHI/RenderingCommands.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

namespace {

using namespace sparrow::rhi;
using sparrow::ErrorCode;

struct Fixture {
    sparrow::test::FakeDevice device;
    std::unique_ptr<ITexture> color = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::Rgba8Unorm, TextureUsage::ColorAttachment, {64, 32, 1}, 2, 1
    }).Value();
    std::unique_ptr<ITexture> depth = device.CreateTexture({
        TextureDimension::Texture2D, TextureFormat::D32Float, TextureUsage::DepthAttachment, {64, 32, 1}
    }).Value();
    std::unique_ptr<ITextureView> colorView = device.CreateTextureView(*color, {}).Value();
    std::unique_ptr<ITextureView> colorMip = device.CreateTextureView(*color, {TextureAspect::Color, 1}).Value();
    std::unique_ptr<ITextureView> depthView = device.CreateTextureView(*depth, {TextureAspect::Depth}).Value();
    std::unique_ptr<ICommandList> command = device.CreateCommandList().Value();

    RenderingDesc Targets() const {
        RenderingDesc desc;
        desc.extent = {64, 32};
        desc.colors = {{colorView.get(), AttachmentLoadOp::Clear, AttachmentStoreOp::Store, {0.25f, 0.5f, 0.75f, 1.0f}}};
        desc.depth = DepthAttachmentDesc{depthView.get(), AttachmentLoadOp::Clear, AttachmentStoreOp::Discard, 0.5f};
        return desc;
    }
};

}  // namespace

SP_TEST(rendering_begins_with_color_and_depth_attachments) {
    Fixture fixture;
    SP_CHECK(fixture.command->Begin());
    SP_CHECK(fixture.command->BeginRendering(fixture.Targets()));
    SP_CHECK(fixture.command->EndRendering());
    SP_CHECK(fixture.command->End());
}

SP_TEST(rendering_rejects_mismatched_aspect_and_mip_extent_before_recording) {
    Fixture fixture;
    SP_CHECK(fixture.command->Begin());
    auto targets = fixture.Targets();
    targets.colors.front().view = fixture.depthView.get();
    auto result = fixture.command->BeginRendering(targets);
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
    targets.colors.front().view = fixture.colorMip.get();
    result = fixture.command->BeginRendering(targets);
    SP_CHECK(!result && result.ErrorValue().code == ErrorCode::InvalidArgument);
    const auto& events = static_cast<const sparrow::test::FakeCommandList&>(*fixture.command).Events();
    SP_CHECK(events.empty());
    targets.extent = {32, 16};
    SP_CHECK(fixture.command->BeginRendering(targets));
    SP_CHECK(fixture.command->EndRendering());
}

SP_TEST(rendering_rejects_pipeline_with_incompatible_depth_format) {
    Fixture fixture;
    sparrow::test::FakeShaderModule vertex(fixture.device.OwnerId());
    sparrow::test::FakeShaderModule fragment(fixture.device.OwnerId());
    GraphicsPipelineDesc pipelineDesc;
    pipelineDesc.vertex = &vertex;
    pipelineDesc.fragment = &fragment;
    pipelineDesc.colorFormat = ColorFormat::Rgba8Unorm;
    auto colorOnly = fixture.device.CreateGraphicsPipeline(pipelineDesc).Value();
    pipelineDesc.depthFormat = TextureFormat::D32Float;
    pipelineDesc.depthTest = true;
    pipelineDesc.depthWrite = true;
    auto withDepth = fixture.device.CreateGraphicsPipeline(pipelineDesc).Value();

    SP_CHECK(fixture.command->Begin());
    SP_CHECK(fixture.command->BeginRendering(fixture.Targets()));
    const auto rejected = fixture.command->BindPipeline(colorOnly.get());
    SP_CHECK(!rejected && rejected.ErrorValue().code == ErrorCode::InvalidPipelineDescription);
    const auto& events = static_cast<const sparrow::test::FakeCommandList&>(*fixture.command).Events();
    SP_CHECK(events == std::vector<std::string>{"BeginRendering"});
    SP_CHECK(fixture.command->BindPipeline(withDepth.get()));
    SP_CHECK(fixture.command->Draw(3, 1, 0, 0));
    SP_CHECK(fixture.command->EndRendering());
}
