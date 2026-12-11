#include "Graphic/SpVKCommon.h"
#include "SpApplication.h"
#include "SpLog.h"

#include <type_traits>

static_assert(std::is_class_v<spe::SpApplication>);
static_assert(std::is_class_v<spe::SpLog>);
static_assert(VK_HEADER_VERSION > 0);

int main()
{
    // Compat compile check: the legacy SpLog macro still compiles and routes
    // through the Foundation facade (the brief's Task 5 Step 1 compile test).
    SpLogInfo("compat message");
    return 0;
}
