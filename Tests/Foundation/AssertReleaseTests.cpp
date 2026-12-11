#include <Sparrow/Foundation/Assert.h>

int sideEffects = 0;

int main() {
    SP_ASSERT(++sideEffects == 1, "not evaluated in release");
    return sideEffects == 0 ? 0 : 1;
}
