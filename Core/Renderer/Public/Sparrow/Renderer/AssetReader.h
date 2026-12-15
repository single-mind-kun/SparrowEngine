#pragma once

#include <Sparrow/Foundation/Result.h>

#include <cstddef>
#include <vector>

namespace sparrow::renderer {

// 资产读取接口：按相对路径返回字节，供 Pass 加载 SPIR-V 等资源。
class IAssetReader {
public:
    virtual ~IAssetReader() = default;
    virtual sparrow::Result<std::vector<std::byte>> Read(const char* path) = 0;
};

}  // namespace sparrow::renderer
