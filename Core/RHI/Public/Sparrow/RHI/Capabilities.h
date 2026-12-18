#pragma once

#include <Sparrow/RHI/Types.h>

#include <cstdint>
#include <string>

namespace sparrow::rhi {

using AdapterId = std::uint32_t;

enum class DeviceType {
    Other,
    IntegratedGpu,
    DiscreteGpu,
    VirtualGpu,
    Cpu,
};

struct DeviceCapabilities {
    bool dynamicRendering = false;
    bool swapchain = false;
    bool synchronization2 = false;
};

struct AdapterInfo {
    AdapterId id = 0;
    std::string name;
    GraphicsBackend backend = GraphicsBackend::Fake;
    DeviceType deviceType = DeviceType::Other;
    DeviceCapabilities capabilities;
};

}  // namespace sparrow::rhi
