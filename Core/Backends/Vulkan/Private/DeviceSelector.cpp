#include "DeviceSelector.h"

#include <vulkan/vulkan.h>

#include <algorithm>
#include <string>

namespace sparrow::vulkan {
namespace {

bool HasExtension(const PhysicalDeviceInfo& info, const char* name) {
    return std::find(info.extensions.begin(), info.extensions.end(), name) != info.extensions.end();
}

bool HasGraphicsQueue(const PhysicalDeviceInfo& info) {
    return std::any_of(info.queueFamilies.begin(), info.queueFamilies.end(),
                       [](const QueueFamilyInfo& f) { return f.graphics; });
}

bool HasPresentQueue(const PhysicalDeviceInfo& info) {
    return std::any_of(info.queueFamilies.begin(), info.queueFamilies.end(),
                       [](const QueueFamilyInfo& f) { return f.present; });
}

int DeviceTypeScore(sparrow::rhi::DeviceType type) {
    switch (type) {
        case sparrow::rhi::DeviceType::DiscreteGpu:
            return 3;
        case sparrow::rhi::DeviceType::VirtualGpu:
            return 2;
        case sparrow::rhi::DeviceType::IntegratedGpu:
            return 1;
        default:
            return 0;
    }
}

}  // namespace

DeviceEvaluation Evaluate(const PhysicalDeviceInfo& info) {
    DeviceEvaluation evaluation;
    evaluation.suitable = true;

    if (info.apiVersion < VK_API_VERSION_1_3) {
        evaluation.reasons.push_back("missing Vulkan 1.3");
        evaluation.suitable = false;
    }
    if (!HasExtension(info, VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
        evaluation.reasons.push_back("missing VK_KHR_swapchain");
        evaluation.suitable = false;
    }
    if (!info.dynamicRendering) {
        evaluation.reasons.push_back("missing dynamic rendering");
        evaluation.suitable = false;
    }
    if (!info.synchronization2) {
        evaluation.reasons.push_back("missing synchronization2");
        evaluation.suitable = false;
    }
    if (!HasGraphicsQueue(info)) {
        evaluation.reasons.push_back("no graphics queue family");
        evaluation.suitable = false;
    }
    if (!HasPresentQueue(info) || !info.surfaceSupport) {
        evaluation.reasons.push_back("no present support");
        evaluation.suitable = false;
    }

    return evaluation;
}

sparrow::Result<PhysicalDeviceInfo> SelectDevice(const std::vector<PhysicalDeviceInfo>& candidates) {
    std::vector<PhysicalDeviceInfo> suitable;
    std::vector<std::string> allReasons;

    for (const auto& candidate : candidates) {
        const auto evaluation = Evaluate(candidate);
        if (evaluation.suitable) {
            suitable.push_back(candidate);
        } else {
            for (const auto& reason : evaluation.reasons) {
                allReasons.push_back(candidate.name + ": " + reason);
            }
        }
    }

    if (suitable.empty()) {
        std::string message;
        for (const auto& reason : allReasons) {
            message += reason;
            message += "; ";
        }
        return sparrow::Error{sparrow::ErrorCode::NoSuitableDevice, message}.WithContext("SelectDevice");
    }

    std::sort(suitable.begin(), suitable.end(), [](const PhysicalDeviceInfo& a, const PhysicalDeviceInfo& b) {
        const int scoreA = DeviceTypeScore(a.type);
        const int scoreB = DeviceTypeScore(b.type);
        if (scoreA != scoreB) {
            return scoreA > scoreB;
        }
        if (a.localMemoryBytes != b.localMemoryBytes) {
            return a.localMemoryBytes > b.localMemoryBytes;
        }
        if (a.optionalFeatureCount != b.optionalFeatureCount) {
            return a.optionalFeatureCount > b.optionalFeatureCount;
        }
        return a.stableId < b.stableId;
    });

    return suitable.front();
}

}  // namespace sparrow::vulkan
