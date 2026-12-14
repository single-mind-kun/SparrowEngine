#pragma once

#include <Sparrow/Foundation/Error.h>
#include <Sparrow/Foundation/Result.h>

#include <cstdint>
#include <string>
#include <variant>

namespace sparrow::platform {

// 二维整数尺寸，用于逻辑客户区与 framebuffer 尺寸。
struct Extent {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

inline bool operator==(const Extent& a, const Extent& b) {
    return a.width == b.width && a.height == b.height;
}

inline bool operator!=(const Extent& a, const Extent& b) {
    return !(a == b);
}

// 窗口创建描述符：客户区尺寸必须非零、标题必须非空。
struct WindowDesc {
    Extent clientExtent{};
    std::string title;
    bool resizable = true;
};

// 事件值类型：MVP 仅包含关闭、逻辑尺寸与 framebuffer 尺寸变化。
struct CloseEvent {};
struct WindowResizeEvent {
    Extent extent;
};
struct FramebufferResizeEvent {
    Extent extent;
};

using PlatformEvent = std::variant<CloseEvent, WindowResizeEvent, FramebufferResizeEvent>;

// 窗口域错误复用 Foundation 的 Error/ErrorCode，保证结构化且不引入后端类型。
using WindowError = sparrow::Error;

// 拒绝任一零尺寸或空标题的窗口描述符。
inline sparrow::Result<void> ValidateWindowDesc(const WindowDesc& desc) {
    if (desc.clientExtent.width == 0 || desc.clientExtent.height == 0) {
        return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "window client extent must be non-zero"}.WithContext("ValidateWindowDesc");
    }
    if (desc.title.empty()) {
        return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "window title must not be empty"}.WithContext("ValidateWindowDesc");
    }
    return {};
}

}  // namespace sparrow::platform
