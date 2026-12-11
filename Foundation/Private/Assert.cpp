#include <Sparrow/Foundation/Assert.h>

#include <Sparrow/Foundation/Log.h>

#include <cstdlib>
#include <string>

namespace sparrow {
namespace {

void RecordFailure(const char* kind,
                   const char* expression,
                   const char* message,
                   SourceLocation location) {
    std::string text = kind;
    if (expression != nullptr && *expression != '\0') {
        text += " (";
        text += expression;
        text += ")";
    }
    if (message != nullptr && *message != '\0') {
        text += ": ";
        text += message;
    }
    WriteLog(LogRecord{LogLevel::Error, text, location});
}

}  // namespace

[[noreturn]] void AssertFail(const char* expression,
                             const char* message,
                             SourceLocation location) {
    RecordFailure("Assertion failed", expression, message, location);
    std::abort();
}

[[noreturn]] void Unreachable(const char* message, SourceLocation location) {
    RecordFailure("Unreachable code reached", nullptr, message, location);
    std::abort();
}

}  // namespace sparrow
