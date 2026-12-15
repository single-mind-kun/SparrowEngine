#include "VulkanDiagnostics.h"

#include <string>
#include <utility>

namespace sparrow::vulkan {
namespace {

const char* SeverityToString(VkDebugUtilsMessageSeverityFlagBitsEXT severity) {
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        return "error";
    }
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        return "warning";
    }
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
        return "info";
    }
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT) {
        return "verbose";
    }
    return "unknown";
}

const char* TypeToString(VkDebugUtilsMessageTypeFlagsEXT type) {
    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT) {
        return "validation";
    }
    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT) {
        return "performance";
    }
    if (type & VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT) {
        return "general";
    }
    return "unknown";
}

}  // namespace

VulkanDiagnostics::VulkanDiagnostics(sparrow::LogSink sink) : sink_(std::move(sink)) {}

sparrow::Result<std::unique_ptr<VulkanDiagnostics>> VulkanDiagnostics::Create(
    IVulkanInstanceApi& api,
    VkInstance instance,
    sparrow::LogSink sink) {
    auto diagnostics = std::unique_ptr<VulkanDiagnostics>(new VulkanDiagnostics(std::move(sink)));
    diagnostics->api_ = &api;
    diagnostics->instance_ = instance;

    VkDebugUtilsMessengerCreateInfoEXT info{};
    info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                       VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    info.pfnUserCallback = &VulkanDiagnostics::DebugCallback;
    info.pUserData = diagnostics.get();

    VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
    const VkResult result = api.CreateDebugUtilsMessengerEXT(instance, &info, &messenger);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateDebugUtilsMessengerEXT failed: " + std::to_string(result)}
            .WithContext("vkCreateDebugUtilsMessengerEXT");
    }
    diagnostics->messenger_ = messenger;
    return diagnostics;
}

VulkanDiagnostics::~VulkanDiagnostics() {
    if (messenger_ != VK_NULL_HANDLE && api_ != nullptr) {
        api_->DestroyDebugUtilsMessengerEXT(instance_, messenger_);
        messenger_ = VK_NULL_HANDLE;
    }
}

void VulkanDiagnostics::OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                  VkDebugUtilsMessageTypeFlagsEXT type,
                                  const char* text) {
    sparrow::LogLevel level = sparrow::LogLevel::Info;
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
        level = sparrow::LogLevel::Error;
        ++errorCount_;
    } else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        level = sparrow::LogLevel::Warning;
    } else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT) {
        level = sparrow::LogLevel::Info;
    } else if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT) {
        level = sparrow::LogLevel::Debug;
    }

    const std::string message = std::string("[") + SeverityToString(severity) + "][" + TypeToString(type) + "] " +
                                (text != nullptr ? text : "");
    if (sink_) {
        sink_(sparrow::LogRecord{level, message, {}});
    }
}

VkBool32 VulkanDiagnostics::DebugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT severity,
                                          VkDebugUtilsMessageTypeFlagsEXT type,
                                          const VkDebugUtilsMessengerCallbackDataEXT* data,
                                          void* userData) {
    auto* self = static_cast<VulkanDiagnostics*>(userData);
    if (self != nullptr) {
        self->OnMessage(severity, type, data != nullptr ? data->pMessage : "");
    }
    return VK_FALSE;
}

}  // namespace sparrow::vulkan
