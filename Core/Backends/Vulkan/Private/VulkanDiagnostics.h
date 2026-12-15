#pragma once

#include <Sparrow/Foundation/Log.h>
#include <Sparrow/Foundation/Result.h>

#include "VulkanInstanceApi.h"

#include <cstddef>
#include <memory>

namespace sparrow::vulkan {

// Validation/Debug Messenger 诊断：把 Vulkan 消息映射到 Foundation 日志并累计错误。
class VulkanDiagnostics {
public:
    explicit VulkanDiagnostics(sparrow::LogSink sink);

    // 生产路径：创建 Debug Messenger 并接管其生命周期。
    static sparrow::Result<std::unique_ptr<VulkanDiagnostics>> Create(
        IVulkanInstanceApi& api,
        VkInstance instance,
        sparrow::LogSink sink);

    ~VulkanDiagnostics();

    void OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                   VkDebugUtilsMessageTypeFlagsEXT type,
                   const char* text);

    std::size_t ErrorCount() const { return errorCount_; }

    static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT severity,
        VkDebugUtilsMessageTypeFlagsEXT type,
        const VkDebugUtilsMessengerCallbackDataEXT* data,
        void* userData);

private:
    IVulkanInstanceApi* api_ = nullptr;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkDebugUtilsMessengerEXT messenger_ = VK_NULL_HANDLE;
    sparrow::LogSink sink_;
    std::size_t errorCount_ = 0;
};

}  // namespace sparrow::vulkan
