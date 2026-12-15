#pragma once

#include <Sparrow/Foundation/Result.h>

#include "PhysicalDeviceInfo.h"

#include <string>
#include <vector>

namespace sparrow::vulkan {

struct DeviceEvaluation {
    bool suitable = false;
    std::vector<std::string> reasons;
};

// 检查单个候选是否满足 MVP 必需条件，并给出拒绝原因。
DeviceEvaluation Evaluate(const PhysicalDeviceInfo& info);

// 过滤、确定性评分并选择最佳设备；无适用设备时返回汇总原因的错误。
sparrow::Result<PhysicalDeviceInfo> SelectDevice(const std::vector<PhysicalDeviceInfo>& candidates);

}  // namespace sparrow::vulkan
