#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/CommandList.h>
#include <Sparrow/RHI/Device.h>
#include <Sparrow/RHI/GraphicsPipeline.h>
#include <Sparrow/RHI/ShaderModule.h>
#include <Sparrow/Renderer/AssetReader.h>

#include <memory>

namespace sparrow::renderer {

// MVP 最小三角形 Pass：初始化时创建 Shader/Buffer/Pipeline，帧内只编码绘制。
class TrianglePass {
public:
    TrianglePass(const TrianglePass&) = delete;
    TrianglePass& operator=(const TrianglePass&) = delete;

    static sparrow::Result<std::unique_ptr<TrianglePass>> Create(
        sparrow::rhi::IDevice& device,
        IAssetReader& assets,
        sparrow::rhi::ColorFormat colorFormat);

    sparrow::Result<void> Record(sparrow::rhi::ICommandList& commandList, const sparrow::rhi::RenderingTarget& target);
    sparrow::Result<void> RecreatePipeline(sparrow::rhi::ColorFormat format);

private:
    TrianglePass() = default;

    sparrow::rhi::IDevice* device_ = nullptr;
    sparrow::rhi::ColorFormat pipelineFormat_ = sparrow::rhi::ColorFormat::Unknown;
    std::unique_ptr<sparrow::rhi::IShaderModule> vertex_;
    std::unique_ptr<sparrow::rhi::IShaderModule> fragment_;
    std::unique_ptr<sparrow::rhi::IBuffer> vertexBuffer_;
    std::unique_ptr<sparrow::rhi::IGraphicsPipeline> pipeline_;
};

}  // namespace sparrow::renderer
