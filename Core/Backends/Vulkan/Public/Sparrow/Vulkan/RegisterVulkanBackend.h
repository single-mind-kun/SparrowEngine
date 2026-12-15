#pragma once

#include <Sparrow/RHI/BackendRegistry.h>

namespace sparrow::vulkan {

// 向给定 BackendRegistry 注册 Vulkan 后端工厂。Vulkan 类型不进入公共接口。
void RegisterVulkanBackend(sparrow::rhi::BackendRegistry& registry);

}  // namespace sparrow::vulkan
