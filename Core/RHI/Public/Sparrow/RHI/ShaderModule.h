#pragma once

#include <Sparrow/Foundation/Result.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace sparrow::rhi {

enum class ShaderStage {
    Vertex,
    Fragment,
    Compute,
};

struct ShaderModuleDesc {
    ShaderStage stage = ShaderStage::Vertex;
    const std::byte* code = nullptr;
    std::uint64_t codeSize = 0;
};

class IShaderModule {
public:
    IShaderModule(const IShaderModule&) = delete;
    IShaderModule& operator=(const IShaderModule&) = delete;

    virtual ~IShaderModule() = default;
    virtual bool IsValid() const = 0;

protected:
    IShaderModule() = default;
};

// 校验 SPIR-V 字节码：非空、4 字节对齐、魔数正确、stage 受支持。
inline sparrow::Result<void> ValidateShaderModule(const ShaderModuleDesc& desc) {
    if (desc.stage != ShaderStage::Vertex && desc.stage != ShaderStage::Fragment) {
        return sparrow::Error{sparrow::ErrorCode::InvalidShaderCode, "unsupported shader stage"}.WithContext("ValidateShaderModule");
    }
    if (desc.code == nullptr || desc.codeSize == 0) {
        return sparrow::Error{sparrow::ErrorCode::InvalidShaderCode, "shader code is empty"}.WithContext("ValidateShaderModule");
    }
    if (desc.codeSize % 4 != 0) {
        return sparrow::Error{sparrow::ErrorCode::InvalidShaderCode, "shader code must be 4-byte aligned"}.WithContext("ValidateShaderModule");
    }
    std::uint32_t magic = 0;
    std::memcpy(&magic, desc.code, sizeof(magic));
    if (magic != 0x07230203u) {
        return sparrow::Error{sparrow::ErrorCode::InvalidShaderCode, "invalid SPIR-V magic"}.WithContext("ValidateShaderModule");
    }
    return {};
}

}  // namespace sparrow::rhi
