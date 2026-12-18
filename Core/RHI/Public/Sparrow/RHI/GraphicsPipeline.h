#pragma once

#include <Sparrow/Foundation/Result.h>
#include <Sparrow/RHI/BindingLayout.h>
#include <Sparrow/RHI/RenderingCommands.h>
#include <Sparrow/RHI/ShaderModule.h>
#include <Sparrow/RHI/Types.h>

#include <cstdint>
#include <vector>

namespace sparrow::rhi {

enum class VertexFormat {
    Float2,
    Float3,
};

struct VertexAttribute {
    std::uint32_t location = 0;
    std::uint32_t binding = 0;
    VertexFormat format = VertexFormat::Float2;
    std::uint32_t offset = 0;
};

struct VertexBinding {
    std::uint32_t binding = 0;
    std::uint32_t stride = 0;
};

enum class PrimitiveTopology {
    TriangleList,
};

enum class CullMode {
    None,
};

enum class DepthCompareOp { Never, Less, Equal, LessEqual, Greater, NotEqual, GreaterEqual, Always };

struct GraphicsPipelineDesc {
    const IShaderModule* vertex = nullptr;
    const IShaderModule* fragment = nullptr;
    std::vector<VertexBinding> bindings;
    std::vector<VertexAttribute> attributes;
    PrimitiveTopology topology = PrimitiveTopology::TriangleList;
    CullMode cullMode = CullMode::None;
    ColorFormat colorFormat = ColorFormat::Unknown;
    std::vector<TextureFormat> colorFormats;
    TextureFormat depthFormat = TextureFormat::Unknown;
    bool depthTest = false;
    bool depthWrite = false;
    DepthCompareOp depthCompare = DepthCompareOp::Less;
    std::vector<const IBindingLayout*> setLayouts;
    std::vector<PushConstantRange> pushConstants;
};

inline AttachmentFormats PipelineAttachmentFormats(const GraphicsPipelineDesc& desc) {
    if (!desc.colorFormats.empty()) {
        return {desc.colorFormats, desc.depthFormat};
    }
    return {{ToTextureFormat(desc.colorFormat)}, desc.depthFormat};
}

class IGraphicsPipeline {
public:
    IGraphicsPipeline(const IGraphicsPipeline&) = delete;
    IGraphicsPipeline& operator=(const IGraphicsPipeline&) = delete;

    virtual ~IGraphicsPipeline() = default;
    virtual const AttachmentFormats& Formats() const = 0;
    virtual const BindingLayoutDesc* SetLayout(std::size_t set) const = 0;

protected:
    IGraphicsPipeline() = default;
};

inline std::uint32_t VertexFormatSize(VertexFormat format) {
    return format == VertexFormat::Float3 ? 12u : 8u;
}

// 校验 MVP Pipeline 描述：两个 stage、唯一 location、binding 存在、stride 足够、color format 有效。
inline sparrow::Result<void> ValidateGraphicsPipeline(const GraphicsPipelineDesc& desc) {
    if (desc.vertex == nullptr || desc.fragment == nullptr) {
        return sparrow::Error{sparrow::ErrorCode::InvalidPipelineDescription, "vertex and fragment shaders are required"}.WithContext("ValidateGraphicsPipeline");
    }
    for (std::size_t i = 0; i < desc.attributes.size(); ++i) {
        for (std::size_t j = i + 1; j < desc.attributes.size(); ++j) {
            if (desc.attributes[i].location == desc.attributes[j].location) {
                return sparrow::Error{sparrow::ErrorCode::InvalidPipelineDescription, "duplicate vertex attribute location"}.WithContext("ValidateGraphicsPipeline");
            }
        }
    }
    for (const auto& attribute : desc.attributes) {
        bool foundBinding = false;
        for (const auto& binding : desc.bindings) {
            if (binding.binding == attribute.binding) {
                foundBinding = true;
                if (attribute.offset + VertexFormatSize(attribute.format) > binding.stride) {
                    return sparrow::Error{sparrow::ErrorCode::InvalidPipelineDescription, "attribute exceeds binding stride"}.WithContext("ValidateGraphicsPipeline");
                }
                break;
            }
        }
        if (!foundBinding) {
            return sparrow::Error{sparrow::ErrorCode::InvalidPipelineDescription, "attribute references unknown binding"}.WithContext("ValidateGraphicsPipeline");
        }
    }
    const auto formats = PipelineAttachmentFormats(desc);
    for (const auto format : formats.colors) {
        if (!IsColorTextureFormat(format)) {
            return Error{ErrorCode::InvalidPipelineDescription, "invalid color attachment format"}.WithContext("ValidateGraphicsPipeline");
        }
    }
    if ((formats.depth != TextureFormat::Unknown && formats.depth != TextureFormat::D32Float) ||
        ((desc.depthTest || desc.depthWrite) && formats.depth == TextureFormat::Unknown) ||
        (desc.depthWrite && !desc.depthTest) ||
        static_cast<unsigned>(desc.depthCompare) > static_cast<unsigned>(DepthCompareOp::Always)) {
        return Error{ErrorCode::InvalidPipelineDescription, "invalid depth attachment configuration"}.WithContext("ValidateGraphicsPipeline");
    }
    return {};
}

}  // namespace sparrow::rhi
