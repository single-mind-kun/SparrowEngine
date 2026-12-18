#pragma once

#include <Sparrow/RHI/Capabilities.h>

#include <cstdint>
#include <string>
#include <vector>

namespace sparrow::vulkan {

// Queue family 的合成能力视图，供设备过滤与规划使用。
struct QueueFamilyInfo {
    std::uint32_t index = 0;
    bool graphics = false;
    bool present = false;
};

// 物理设备的纯数据快照：无 Vulkan 类型，便于 CPU-only 单测。
struct PhysicalDeviceInfo {
    std::uint32_t stableId = 0;
    std::string name;
    std::uint32_t apiVersion = 0;
    std::vector<std::string> extensions;
    bool dynamicRendering = false;
    bool synchronization2 = false;
    std::vector<QueueFamilyInfo> queueFamilies;
    bool surfaceSupport = false;
    sparrow::rhi::DeviceType type = sparrow::rhi::DeviceType::Other;
    std::uint64_t localMemoryBytes = 0;
    int optionalFeatureCount = 0;
    bool samplerAnisotropy = false;
    float maxSamplerAnisotropy = 1.0f;
};

}  // namespace sparrow::vulkan
