#pragma once

#include <Sparrow/Foundation/Result.h>

#include <Sparrow/RHI/Backend.h>
#include <Sparrow/RHI/Types.h>

#include <array>
#include <cstddef>
#include <memory>

namespace sparrow::rhi {

// 后端工厂：根据创建描述符生成一个拥有型后端对象。
using BackendFactory = sparrow::Result<std::unique_ptr<IBackend>> (*)(const BackendCreateDesc&);

// 编译期后端注册表：按 GraphicsBackend 枚举索引，未注册返回 UnsupportedBackend。
class BackendRegistry {
public:
    BackendRegistry() = default;

    sparrow::Result<void> Register(GraphicsBackend backend, BackendFactory factory);
    sparrow::Result<std::unique_ptr<IBackend>> Create(const BackendCreateDesc& desc);

    bool HasFactory(GraphicsBackend backend) const {
        return factories_[static_cast<std::size_t>(backend)] != nullptr;
    }

private:
    static constexpr std::size_t kBackendCount = 4;
    std::array<BackendFactory, kBackendCount> factories_{};
};

}  // namespace sparrow::rhi
