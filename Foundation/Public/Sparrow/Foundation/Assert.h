#pragma once

#include <Sparrow/Foundation/SourceLocation.h>

namespace sparrow {

// Records the assertion failure and terminates the process. Implemented in the
// foundation library so the death probe links against sparrow::foundation.
[[noreturn]] void AssertFail(const char* expression,
                             const char* message,
                             SourceLocation location);

// Records reaching code that should be unreachable and terminates. Unlike
// SP_ASSERT this always fires, in both Debug and Release.
[[noreturn]] void Unreachable(const char* message, SourceLocation location);

}  // namespace sparrow

// SP_UNREACHABLE is the same in Debug and Release: reaching it is always a
// fatal programming error.
#define SP_UNREACHABLE(message) \
    ::sparrow::Unreachable((message), ::sparrow::SourceLocation{__FILE__, __LINE__, __func__})

// SP_ASSERT is configuration-dependent:
//  - Debug (NDEBUG not defined): the condition is evaluated; if it is false the
//    expression string, message and source location are recorded and the
//    process aborts.
//  - Release (NDEBUG defined): the condition is type-checked but never
//    evaluated, so it must not carry side effects.
#if defined(NDEBUG)
#define SP_ASSERT(condition, message) \
    ((void)sizeof(bool(condition)))
#else
#define SP_ASSERT(condition, message) \
    do { \
        if (!(condition)) { \
            ::sparrow::AssertFail(#condition, (message), ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}); \
        } \
    } while (false)
#endif
