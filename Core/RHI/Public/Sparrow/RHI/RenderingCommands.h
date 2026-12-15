#pragma once

#include <Sparrow/RHI/Types.h>

namespace sparrow::rhi {

// 动态渲染目标：MVP 单一 color target。
struct RenderingTarget {
    void* colorView = nullptr;  // 不透明；Vulkan 中为 VkImageView。
    float clearColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    Extent2D extent{};
};

}  // namespace sparrow::rhi
