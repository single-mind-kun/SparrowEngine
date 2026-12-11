#include <Sparrow/Foundation/Error.h>
#include <Sparrow/Foundation/Result.h>
#include <Sparrow/Foundation/Log.h>
int main() { return sizeof(sparrow::Error) > 0 ? 0 : 1; }
