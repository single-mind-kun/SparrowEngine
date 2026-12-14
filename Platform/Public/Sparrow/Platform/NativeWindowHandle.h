#pragma once

#include <Sparrow/Foundation/Result.h>

namespace sparrow::platform {

enum class PlatformTag {
    Unknown,
    Windows,
    Xcb,
    Cocoa,
};

struct WindowsNativeHandle {
    void* instance = nullptr;
    void* window = nullptr;
};

struct XcbNativeHandle {
    void* connection = nullptr;
    void* window = nullptr;
};

struct CocoaNativeHandle {
    void* window = nullptr;
};

// 带平台标签的原生窗口句柄，内部只保存标签与两个不透明指针。
// 公共头不包含任何平台 SDK 头或图形 API 头文件。
class NativeWindowHandle {
public:
    NativeWindowHandle() = default;

    static sparrow::Result<NativeWindowHandle> TryWindows(void* instance, void* window) {
        if (instance == nullptr || window == nullptr) {
            return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "windows handle requires non-null instance and window"}.WithContext("NativeWindowHandle::TryWindows");
        }
        return NativeWindowHandle{PlatformTag::Windows, instance, window};
    }

    static sparrow::Result<NativeWindowHandle> TryXcb(void* connection, void* window) {
        if (connection == nullptr || window == nullptr) {
            return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "xcb handle requires non-null connection and window"}.WithContext("NativeWindowHandle::TryXcb");
        }
        return NativeWindowHandle{PlatformTag::Xcb, connection, window};
    }

    static sparrow::Result<NativeWindowHandle> TryCocoa(void* window) {
        if (window == nullptr) {
            return sparrow::Error{sparrow::ErrorCode::InvalidArgument, "cocoa handle requires non-null window"}.WithContext("NativeWindowHandle::TryCocoa");
        }
        return NativeWindowHandle{PlatformTag::Cocoa, nullptr, window};
    }

    PlatformTag Platform() const { return platform_; }

    sparrow::Result<WindowsNativeHandle> AsWindows() const {
        if (platform_ != PlatformTag::Windows) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "handle is not a Windows handle"}.WithContext("NativeWindowHandle::AsWindows");
        }
        return WindowsNativeHandle{first_, second_};
    }

    sparrow::Result<XcbNativeHandle> AsXcb() const {
        if (platform_ != PlatformTag::Xcb) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "handle is not an Xcb handle"}.WithContext("NativeWindowHandle::AsXcb");
        }
        return XcbNativeHandle{first_, second_};
    }

    sparrow::Result<CocoaNativeHandle> AsCocoa() const {
        if (platform_ != PlatformTag::Cocoa) {
            return sparrow::Error{sparrow::ErrorCode::InvalidState, "handle is not a Cocoa handle"}.WithContext("NativeWindowHandle::AsCocoa");
        }
        return CocoaNativeHandle{second_};
    }

private:
    NativeWindowHandle(PlatformTag platform, void* first, void* second)
        : platform_(platform), first_(first), second_(second) {}

    PlatformTag platform_ = PlatformTag::Unknown;
    void* first_ = nullptr;
    void* second_ = nullptr;
};

}  // namespace sparrow::platform
