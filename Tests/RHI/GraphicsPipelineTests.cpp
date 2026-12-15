#include <Sparrow/RHI/GraphicsPipeline.h>
#include <Sparrow/RHI/RenderingCommands.h>
#include <Sparrow/RHI/ShaderModule.h>

#include "../Fakes/RHI/FakeDevice.h"
#include "../TestSupport/TestHarness.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace {

std::vector<std::byte> ValidSpirv() {
    std::uint32_t magic = 0x07230203u;
    std::vector<std::byte> code(4);
    std::memcpy(code.data(), &magic, 4);
    return code;
}

}  // namespace

SP_TEST(shader_code_must_be_nonempty_and_word_aligned) {
    SP_CHECK(!sparrow::rhi::ValidateShaderModule({sparrow::rhi::ShaderStage::Vertex, nullptr, 0}));
    std::array<std::byte, 3> bad{};
    SP_CHECK(!sparrow::rhi::ValidateShaderModule({sparrow::rhi::ShaderStage::Vertex, bad.data(), 3}));
}

SP_TEST(mvp_accepts_vertex_and_fragment_only) {
    auto code = ValidSpirv();
    SP_CHECK(sparrow::rhi::ValidateShaderModule({sparrow::rhi::ShaderStage::Vertex, code.data(), code.size()}));
    SP_CHECK(!sparrow::rhi::ValidateShaderModule({sparrow::rhi::ShaderStage::Compute, code.data(), code.size()}));
}

SP_TEST(mvp_pipeline_requires_both_stages) {
    sparrow::test::FakeDevice device;
    auto code = ValidSpirv();
    auto vertex = device.CreateShaderModule({sparrow::rhi::ShaderStage::Vertex, code.data(), code.size()}).Value();
    auto fragment = device.CreateShaderModule({sparrow::rhi::ShaderStage::Fragment, code.data(), code.size()}).Value();
    sparrow::rhi::GraphicsPipelineDesc desc;
    desc.vertex = vertex.get();
    desc.fragment = fragment.get();
    desc.bindings = {{0, 20}};
    desc.attributes = {{0, 0, sparrow::rhi::VertexFormat::Float2, 0}, {1, 0, sparrow::rhi::VertexFormat::Float3, 8}};
    desc.colorFormat = sparrow::rhi::ColorFormat::Bgra8Srgb;
    SP_CHECK(sparrow::rhi::ValidateGraphicsPipeline(desc));
    desc.fragment = nullptr;
    SP_CHECK(!sparrow::rhi::ValidateGraphicsPipeline(desc));
}

SP_TEST(vertex_locations_are_unique) {
    auto code = ValidSpirv();
    sparrow::rhi::GraphicsPipelineDesc desc;
    desc.bindings = {{0, 20}};
    desc.attributes = {{0, 0, sparrow::rhi::VertexFormat::Float2, 0}, {0, 0, sparrow::rhi::VertexFormat::Float2, 8}};
    desc.colorFormat = sparrow::rhi::ColorFormat::Bgra8Srgb;
    SP_CHECK(!sparrow::rhi::ValidateGraphicsPipeline(desc));
}

SP_TEST(draw_commands_record_in_order) {
    sparrow::test::FakeDevice device;
    auto code = ValidSpirv();
    auto vertex = device.CreateShaderModule({sparrow::rhi::ShaderStage::Vertex, code.data(), code.size()}).Value();
    auto fragment = device.CreateShaderModule({sparrow::rhi::ShaderStage::Fragment, code.data(), code.size()}).Value();
    sparrow::rhi::GraphicsPipelineDesc desc;
    desc.vertex = vertex.get();
    desc.fragment = fragment.get();
    desc.bindings = {{0, 20}};
    desc.attributes = {{0, 0, sparrow::rhi::VertexFormat::Float2, 0}, {1, 0, sparrow::rhi::VertexFormat::Float3, 8}};
    desc.colorFormat = sparrow::rhi::ColorFormat::Bgra8Srgb;
    auto pipeline = device.CreateGraphicsPipeline(desc).Value();
    auto buffer = device.CreateBuffer({60, sparrow::rhi::BufferUsage::Vertex, sparrow::rhi::MemoryAccess::CpuToGpu}).Value();

    auto cmd = device.CreateCommandList().Value();
    cmd->Begin();
    sparrow::rhi::RenderingTarget target;
    target.extent = {800, 600};
    cmd->BeginRendering(target);
    cmd->BindPipeline(pipeline.get());
    cmd->BindVertexBuffer(0, buffer.get(), 0);
    cmd->Draw(3, 1, 0, 0);
    cmd->EndRendering();

    auto* fake = static_cast<sparrow::test::FakeCommandList*>(cmd.get());
    SP_CHECK(fake->Events() == std::vector<std::string>{"BeginRendering", "BindPipeline", "BindVertexBuffer", "Draw:3:1", "EndRendering"});
}
