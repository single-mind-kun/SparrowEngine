#pragma once

#include <Sparrow/Foundation/SourceLocation.h>

#include <bundled/format.h>

#include <functional>
#include <string>
#include <utility>

namespace sparrow {

enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warning,
    Error,
};

struct LogRecord {
    LogLevel level;
    std::string message;
    SourceLocation source;
};

using LogSink = std::function<void(const LogRecord&)>;

void SetLogSink(LogSink sink);
void SetMinimumLogLevel(LogLevel level);
void WriteLog(const LogRecord& record);

// Header-only variadic convenience: formats `fmt` with `args` using fmt and
// forwards the result through the non-variadic WriteLog overload above. This is
// what the SP_LOG_* macros call so that call sites can keep using fmt-style
// `{0}` placeholders without any logging-backend types leaking into the public
// header.
template <typename... Args>
void WriteLog(LogLevel level, SourceLocation source, fmt::format_string<Args...> fmt, Args&&... args) {
    WriteLog(LogRecord{level, fmt::format(fmt, std::forward<Args>(args)...), source});
}

}  // namespace sparrow

#define SP_LOG_TRACE(...) \
    ::sparrow::WriteLog(::sparrow::LogLevel::Trace, ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}, __VA_ARGS__)

#define SP_LOG_DEBUG(...) \
    ::sparrow::WriteLog(::sparrow::LogLevel::Debug, ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}, __VA_ARGS__)

#define SP_LOG_INFO(...) \
    ::sparrow::WriteLog(::sparrow::LogLevel::Info, ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}, __VA_ARGS__)

#define SP_LOG_WARNING(...) \
    ::sparrow::WriteLog(::sparrow::LogLevel::Warning, ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}, __VA_ARGS__)

#define SP_LOG_ERROR(...) \
    ::sparrow::WriteLog(::sparrow::LogLevel::Error, ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}, __VA_ARGS__)
