#include "VulkanInstance.h"

#include <set>
#include <string>

namespace sparrow::vulkan {
namespace {

constexpr const char* kValidationLayer = "VK_LAYER_KHRONOS_validation";

}  // namespace

sparrow::Result<std::unique_ptr<VulkanInstance>> VulkanInstance::Create(
    IVulkanInstanceApi& api,
    const std::vector<const char*>& requiredExtensions,
    bool enableValidation) {
    const auto availableExtensions = api.EnumerateExtensions();
    const auto availableLayers = api.EnumerateLayers();

    const std::set<std::string> extensionSet(availableExtensions.begin(), availableExtensions.end());
    const std::set<std::string> layerSet(availableLayers.begin(), availableLayers.end());

    for (const char* extension : requiredExtensions) {
        if (extensionSet.find(extension) == extensionSet.end()) {
            return sparrow::Error{sparrow::ErrorCode::NotFound, std::string("missing instance extension: ") + extension}
                .WithContext("VulkanInstance::Create");
        }
    }

    std::vector<const char*> enabledLayers;
    if (enableValidation) {
        if (layerSet.find(kValidationLayer) == layerSet.end()) {
            return sparrow::Error{sparrow::ErrorCode::NotFound, std::string("validation layer not available: ") + kValidationLayer}
                .WithContext("VulkanInstance::Create");
        }
        enabledLayers.push_back(kValidationLayer);
    }

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "SparrowEngine";
    appInfo.apiVersion = VK_API_VERSION_1_3;

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = static_cast<std::uint32_t>(requiredExtensions.size());
    createInfo.ppEnabledExtensionNames = requiredExtensions.empty() ? nullptr : requiredExtensions.data();
    createInfo.enabledLayerCount = static_cast<std::uint32_t>(enabledLayers.size());
    createInfo.ppEnabledLayerNames = enabledLayers.empty() ? nullptr : enabledLayers.data();

    VkInstance instance = VK_NULL_HANDLE;
    const VkResult result = api.CreateInstance(&createInfo, &instance);
    if (result != VK_SUCCESS) {
        return sparrow::Error{sparrow::ErrorCode::BackendFailure, "vkCreateInstance failed: " + std::to_string(result)}
            .WithContext("vkCreateInstance");
    }

    return std::unique_ptr<VulkanInstance>(new VulkanInstance(api, instance));
}

VulkanInstance::VulkanInstance(IVulkanInstanceApi& api, VkInstance instance) : api_(api), instance_(instance) {}

VulkanInstance::~VulkanInstance() {
    if (instance_ != VK_NULL_HANDLE) {
        api_.DestroyInstance(instance_);
        instance_ = VK_NULL_HANDLE;
    }
}

}  // namespace sparrow::vulkan
