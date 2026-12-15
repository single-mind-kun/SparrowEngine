#pragma once

#include <Sparrow/Foundation/Result.h>

#include "PhysicalDeviceInfo.h"

#include <cstdint>
#include <vector>

namespace sparrow::vulkan {

struct QueuePlan {
    std::uint32_t graphicsFamily = 0;
    std::uint32_t presentFamily = 0;
    std::vector<std::uint32_t> uniqueFamilies;
};

// 从候选 queue family 中规划图形/呈现 family，支持共享与分离。
sparrow::Result<QueuePlan> PlanQueues(const std::vector<QueueFamilyInfo>& families);

}  // namespace sparrow::vulkan
