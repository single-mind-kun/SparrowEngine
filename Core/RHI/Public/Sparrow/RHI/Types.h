#pragma once

namespace sparrow::rhi {

// 图形后端枚举，用于工厂选择实现；不暴露任何后端原生类型。
enum class GraphicsBackend {
    Fake,
    Vulkan,
    D3D12,
    Metal,
};

struct BackendCreateDesc {
    GraphicsBackend backend = GraphicsBackend::Fake;
    bool enableValidation = false;
};

}  // namespace sparrow::rhi
