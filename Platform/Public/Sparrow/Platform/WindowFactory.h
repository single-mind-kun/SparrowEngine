#pragma once

#include <Sparrow/Platform/IWindow.h>
#include <Sparrow/Platform/WindowTypes.h>

#include <functional>
#include <memory>

namespace sparrow::platform {

using CreateWindowFn = std::function<sparrow::Result<std::unique_ptr<IWindow>>(const WindowDesc&)>;

// 窗口后端注册表：应用在组合根注册具体后端，未注册时返回 Unsupported。
// 纯头文件实现，调用方无需链接任何图形/窗口后端。
class WindowFactory {
public:
    static void Register(CreateWindowFn fn) {
        GetFactory() = std::move(fn);
    }

    static sparrow::Result<std::unique_ptr<IWindow>> Create(const WindowDesc& desc) {
        const auto& fn = GetFactory();
        if (!fn) {
            return sparrow::Error{sparrow::ErrorCode::Unsupported, "no window backend registered"}.WithContext("WindowFactory::Create");
        }
        return fn(desc);
    }

private:
    static CreateWindowFn& GetFactory() {
        static CreateWindowFn fn;
        return fn;
    }
};

}  // namespace sparrow::platform
