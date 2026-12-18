#include <Sparrow/Foundation/Assert.h>

#include <cstdlib>

int main() {
#ifdef _MSC_VER
    // Keep the intentional abort non-interactive under CTest.
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    SP_ASSERT(false, "expected death");
    return 0;
}
