#include <Sparrow/RHI/Backend.h>
#include <Sparrow/RHI/Device.h>
#include <Sparrow/RHI/Queue.h>

#include <type_traits>

static_assert(!std::is_copy_constructible_v<sparrow::rhi::IDevice>);
static_assert(!std::is_copy_constructible_v<sparrow::rhi::IBackend>);
static_assert(!std::is_copy_constructible_v<sparrow::rhi::IQueue>);

int main() {
    return 0;
}
