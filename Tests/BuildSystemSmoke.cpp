#include "Graphic/SpVKCommon.h"
#include "SpApplication.h"
#include "SpLog.h"

#include <type_traits>

static_assert(std::is_class_v<spe::SpApplication>);
static_assert(std::is_class_v<spe::SpLog>);
static_assert(VK_HEADER_VERSION > 0);

int main()
{
    return 0;
}
