#include "DeviceSelector.h"

#include "../../TestSupport/TestHarness.h"

#include <vulkan/vulkan.h>

#include <string>
#include <utility>

namespace {

using sparrow::vulkan::PhysicalDeviceInfo;

PhysicalDeviceInfo CapableDiscreteGpu() {
    PhysicalDeviceInfo info;
    info.stableId = 1;
    info.name = "Test GPU";
    info.apiVersion = VK_API_VERSION_1_3;
    info.extensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};
    info.dynamicRendering = true;
    info.synchronization2 = true;
    info.queueFamilies = {{0, true, true}};
    info.surfaceSupport = true;
    info.type = sparrow::rhi::DeviceType::DiscreteGpu;
    info.localMemoryBytes = 1024;
    return info;
}

PhysicalDeviceInfo CapableGpu(std::string name, std::uint64_t memory, std::uint32_t stableId) {
    auto info = CapableDiscreteGpu();
    info.name = std::move(name);
    info.localMemoryBytes = memory;
    info.stableId = stableId;
    return info;
}

PhysicalDeviceInfo MissingApi13(PhysicalDeviceInfo info) {
    info.apiVersion = VK_API_VERSION_1_2;
    return info;
}

PhysicalDeviceInfo MissingSwapchain(PhysicalDeviceInfo info) {
    info.extensions.clear();
    return info;
}

PhysicalDeviceInfo MissingDynamicRendering(PhysicalDeviceInfo info) {
    info.dynamicRendering = false;
    return info;
}

PhysicalDeviceInfo MissingSynchronization2(PhysicalDeviceInfo info) {
    info.synchronization2 = false;
    return info;
}

PhysicalDeviceInfo MissingGraphics(PhysicalDeviceInfo info) {
    info.queueFamilies = {{0, false, true}};
    return info;
}

PhysicalDeviceInfo MissingPresent(PhysicalDeviceInfo info) {
    info.queueFamilies = {{0, true, false}};
    info.surfaceSupport = false;
    return info;
}

PhysicalDeviceInfo NamedMissing(std::string name) {
    auto info = CapableDiscreteGpu();
    info.name = std::move(name);
    info.dynamicRendering = false;
    return info;
}

}  // namespace

SP_TEST(selector_rejects_each_missing_requirement) {
    auto base = CapableDiscreteGpu();
    for (auto mutation : {MissingApi13, MissingSwapchain, MissingDynamicRendering, MissingSynchronization2, MissingGraphics, MissingPresent}) {
        auto result = sparrow::vulkan::Evaluate(mutation(base));
        SP_CHECK(!result.suitable && !result.reasons.empty());
    }
}

SP_TEST(no_device_error_lists_every_candidate) {
    auto result = sparrow::vulkan::SelectDevice({NamedMissing("A"), NamedMissing("B")});
    SP_CHECK(!result);
    SP_CHECK(result.ErrorValue().message.find("A") != std::string::npos);
    SP_CHECK(result.ErrorValue().message.find("B") != std::string::npos);
}

SP_TEST(selector_is_stable_when_enumeration_order_changes) {
    auto a = CapableGpu("A", 100, 9);
    auto b = CapableGpu("B", 100, 3);
    SP_CHECK(sparrow::vulkan::SelectDevice({a, b}).Value().stableId == 3);
    SP_CHECK(sparrow::vulkan::SelectDevice({b, a}).Value().stableId == 3);
}

SP_TEST(selector_prefers_discrete_over_integrated) {
    auto discrete = CapableDiscreteGpu();
    auto integrated = CapableDiscreteGpu();
    integrated.type = sparrow::rhi::DeviceType::IntegratedGpu;
    integrated.stableId = 0;
    discrete.stableId = 99;
    SP_CHECK(sparrow::vulkan::SelectDevice({integrated, discrete}).Value().stableId == 99);
}
