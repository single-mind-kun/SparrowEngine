#pragma once

#include <Sparrow/RHI/GraphicsPipeline.h>

#include <array>
#include <vector>

namespace sparrow::renderer {

// MVP 三角形顶点：位置 float2 + 颜色 float3，共 20 字节。
struct TriangleVertex {
    std::array<float, 2> position;
    std::array<float, 3> color;
};

inline std::vector<TriangleVertex> MvpTriangleVertices() {
    return {
        TriangleVertex{{-0.5f, 0.5f}, {1.0f, 0.0f, 0.0f}},
        TriangleVertex{{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
        TriangleVertex{{0.0f, -0.5f}, {0.0f, 0.0f, 1.0f}},
    };
}

// 与 MvpTriangle.vert 的 location 约定一致的顶点布局。
inline sparrow::rhi::GraphicsPipelineDesc TriangleVertexLayout() {
    sparrow::rhi::GraphicsPipelineDesc desc;
    desc.bindings = {{0, sizeof(TriangleVertex)}};
    desc.attributes = {
        {0, 0, sparrow::rhi::VertexFormat::Float2, offsetof(TriangleVertex, position)},
        {1, 0, sparrow::rhi::VertexFormat::Float3, offsetof(TriangleVertex, color)},
    };
    desc.topology = sparrow::rhi::PrimitiveTopology::TriangleList;
    desc.cullMode = sparrow::rhi::CullMode::None;
    return desc;
}

}  // namespace sparrow::renderer
