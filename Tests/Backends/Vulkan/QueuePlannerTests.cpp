#include "QueuePlanner.h"

#include "../../TestSupport/TestHarness.h"

#include <cstdint>
#include <vector>

namespace {

sparrow::vulkan::QueueFamilyInfo Family(std::uint32_t index, bool graphics, bool present) {
    sparrow::vulkan::QueueFamilyInfo family;
    family.index = index;
    family.graphics = graphics;
    family.present = present;
    return family;
}

}  // namespace

SP_TEST(queue_plan_deduplicates_shared_family) {
    auto p = sparrow::vulkan::PlanQueues({Family(2, true, true)}).Value();
    SP_CHECK(p.uniqueFamilies == std::vector<std::uint32_t>{2});
}

SP_TEST(queue_plan_keeps_split_families) {
    auto p = sparrow::vulkan::PlanQueues({Family(1, true, false), Family(4, false, true)}).Value();
    SP_CHECK(p.graphicsFamily == 1 && p.presentFamily == 4 && p.uniqueFamilies.size() == 2);
}

SP_TEST(queue_plan_prefers_shared_family) {
    auto p = sparrow::vulkan::PlanQueues({Family(1, true, false), Family(2, true, true)}).Value();
    SP_CHECK(p.graphicsFamily == 2 && p.presentFamily == 2 && p.uniqueFamilies.size() == 1);
}

SP_TEST(queue_plan_rejects_missing_family) {
    auto p = sparrow::vulkan::PlanQueues({Family(0, true, false)});
    SP_CHECK(!p);
}
