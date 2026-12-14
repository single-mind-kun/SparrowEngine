#include "SpApplication.h"
#include "SpLog.h"

#include <type_traits>

static_assert(std::is_class_v<spe::SpApplication>);
static_assert(std::is_class_v<spe::SpLog>);

int main()
{
    // Compat compile check: the legacy SpLog macro still compiles and routes
    // through the Foundation facade.
    SpLogInfo("compat message");
    return 0;
}
