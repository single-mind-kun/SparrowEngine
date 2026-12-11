#pragma once

#include <Sparrow/Foundation/SourceLocation.h>

#include <functional>
#include <string>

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

}  // namespace sparrow

#define SP_LOG_TRACE(message) \
    ::sparrow::WriteLog(::sparrow::LogRecord{::sparrow::LogLevel::Trace, (message), ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}})

#define SP_LOG_DEBUG(message) \
    ::sparrow::WriteLog(::sparrow::LogRecord{::sparrow::LogLevel::Debug, (message), ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}})

#define SP_LOG_INFO(message) \
    ::sparrow::WriteLog(::sparrow::LogRecord{::sparrow::LogLevel::Info, (message), ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}})

#define SP_LOG_WARNING(message) \
    ::sparrow::WriteLog(::sparrow::LogRecord{::sparrow::LogLevel::Warning, (message), ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}})

#define SP_LOG_ERROR(message) \
    ::sparrow::WriteLog(::sparrow::LogRecord{::sparrow::LogLevel::Error, (message), ::sparrow::SourceLocation{__FILE__, __LINE__, __func__}})
