#include "TrianglePass.h"

#include "TriangleData.h"

#include <utility>

namespace sparrow::renderer {

sparrow::Result<std::unique_ptr<TrianglePass>> TrianglePass::Create(
    sparrow::rhi::IDevice& device,
    IAssetReader& assets,
    sparrow::rhi::ColorFormat colorFormat) {
    auto vertexCode = assets.Read("assets/shaders/MvpTriangle.vert.spv");
    if (!vertexCode) {
        return vertexCode.ErrorValue();
    }
    auto fragmentCode = assets.Read("assets/shaders/MvpTriangle.frag.spv");
    if (!fragmentCode) {
        return fragmentCode.ErrorValue();
    }

    auto vertex = device.CreateShaderModule({sparrow::rhi::ShaderStage::Vertex, vertexCode.Value().data(), static_cast<std::uint64_t>(vertexCode.Value().size())});
    if (!vertex) {
        return vertex.ErrorValue().WithContext("TrianglePass::vertexShader");
    }
    auto fragment = device.CreateShaderModule({sparrow::rhi::ShaderStage::Fragment, fragmentCode.Value().data(), static_cast<std::uint64_t>(fragmentCode.Value().size())});
    if (!fragment) {
        return fragment.ErrorValue().WithContext("TrianglePass::fragmentShader");
    }

    const auto vertices = MvpTriangleVertices();
    sparrow::rhi::BufferDesc bufferDesc;
    bufferDesc.size = vertices.size() * sizeof(TriangleVertex);
    bufferDesc.usage = sparrow::rhi::BufferUsage::Vertex;
    bufferDesc.access = sparrow::rhi::MemoryAccess::CpuToGpu;
    auto vertexBuffer = device.CreateBuffer(bufferDesc);
    if (!vertexBuffer) {
        return vertexBuffer.ErrorValue().WithContext("TrianglePass::vertexBuffer");
    }
    auto upload = vertexBuffer.Value()->Upload(0, reinterpret_cast<const std::byte*>(vertices.data()), bufferDesc.size);
    if (!upload) {
        return upload.ErrorValue().WithContext("TrianglePass::upload");
    }

    auto layout = TriangleVertexLayout();
    layout.vertex = vertex.Value().get();
    layout.fragment = fragment.Value().get();
    layout.colorFormat = colorFormat;
    auto pipeline = device.CreateGraphicsPipeline(layout);
    if (!pipeline) {
        return pipeline.ErrorValue().WithContext("TrianglePass::pipeline");
    }

    auto pass = std::unique_ptr<TrianglePass>(new TrianglePass());
    pass->device_ = &device;
    pass->pipelineFormat_ = colorFormat;
    pass->vertex_ = std::move(vertex).Value();
    pass->fragment_ = std::move(fragment).Value();
    pass->vertexBuffer_ = std::move(vertexBuffer).Value();
    pass->pipeline_ = std::move(pipeline).Value();
    return pass;
}

sparrow::Result<void> TrianglePass::RecreatePipeline(sparrow::rhi::ColorFormat format) {
    if (format == pipelineFormat_) {
        return {};
    }
    auto layout = TriangleVertexLayout();
    layout.vertex = vertex_.get();
    layout.fragment = fragment_.get();
    layout.colorFormat = format;
    auto pipeline = device_->CreateGraphicsPipeline(layout);
    if (!pipeline) {
        return pipeline.ErrorValue();
    }
    pipeline_ = std::move(pipeline).Value();
    pipelineFormat_ = format;
    return {};
}

sparrow::Result<void> TrianglePass::Record(sparrow::rhi::ICommandList& commandList, const sparrow::rhi::RenderingTarget& target) {
    auto begin = commandList.BeginRendering(target);
    if (!begin) {
        return begin.ErrorValue().WithContext("TrianglePass::BeginRendering");
    }
    auto bindPipeline = commandList.BindPipeline(pipeline_.get());
    if (!bindPipeline) {
        return bindPipeline.ErrorValue().WithContext("TrianglePass::BindPipeline");
    }
    auto bindBuffer = commandList.BindVertexBuffer(0, vertexBuffer_.get(), 0);
    if (!bindBuffer) {
        return bindBuffer.ErrorValue().WithContext("TrianglePass::BindVertexBuffer");
    }
    auto draw = commandList.Draw(3, 1, 0, 0);
    if (!draw) {
        return draw.ErrorValue().WithContext("TrianglePass::Draw");
    }
    auto end = commandList.EndRendering();
    if (!end) {
        return end.ErrorValue().WithContext("TrianglePass::EndRendering");
    }
    return {};
}

}  // namespace sparrow::renderer
