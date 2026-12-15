#include "QueuePlanner.h"

#include <algorithm>

namespace sparrow::vulkan {

sparrow::Result<QueuePlan> PlanQueues(const std::vector<QueueFamilyInfo>& families) {
    std::uint32_t graphics = UINT32_MAX;
    std::uint32_t present = UINT32_MAX;
    std::uint32_t shared = UINT32_MAX;

    for (const auto& family : families) {
        if (family.graphics && family.present) {
            shared = std::min(shared, family.index);
        }
        if (family.graphics) {
            graphics = std::min(graphics, family.index);
        }
        if (family.present) {
            present = std::min(present, family.index);
        }
    }

    if (shared != UINT32_MAX) {
        graphics = shared;
        present = shared;
    }

    if (graphics == UINT32_MAX || present == UINT32_MAX) {
        return sparrow::Error{sparrow::ErrorCode::NoSuitableDevice, "no graphics/present queue family"}.WithContext("PlanQueues");
    }

    QueuePlan plan;
    plan.graphicsFamily = graphics;
    plan.presentFamily = present;
    plan.uniqueFamilies = {graphics};
    if (present != graphics) {
        plan.uniqueFamilies.push_back(present);
    }
    std::sort(plan.uniqueFamilies.begin(), plan.uniqueFamilies.end());
    return plan;
}

}  // namespace sparrow::vulkan
