#include <Sparrow/Foundation/Log.h>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <memory>
#include <mutex>

namespace sparrow {
namespace {

std::mutex& LogMutex() {
    static std::mutex mutex;
    return mutex;
}

LogSink& CurrentSink() {
    static LogSink sink;
    return sink;
}

LogLevel& MinimumLevel() {
    static LogLevel level = LogLevel::Info;
    return level;
}

spdlog::level::level_enum ToSpdlogLevel(LogLevel level) {
    switch (level) {
        case LogLevel::Trace: return spdlog::level::trace;
        case LogLevel::Debug: return spdlog::level::debug;
        case LogLevel::Info: return spdlog::level::info;
        case LogLevel::Warning: return spdlog::level::warn;
        case LogLevel::Error: return spdlog::level::err;
    }
    return spdlog::level::info;
}

spdlog::logger& DefaultLogger() {
    static spdlog::logger logger(
        "sparrow",
        std::make_shared<spdlog::sinks::stderr_color_sink_mt>());
    // Keep the backend level-neutral so the facade's MinimumLevel() filter in
    // WriteLog is the single source of truth for which records are emitted.
    // Otherwise the default backend level (info) would silently drop Trace and
    // Debug records even after the facade minimum is lowered to Trace.
    logger.set_level(spdlog::level::trace);
    return logger;
}

}  // namespace

void SetLogSink(LogSink sink) {
    std::lock_guard<std::mutex> lock(LogMutex());
    CurrentSink() = std::move(sink);
}

void SetMinimumLogLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(LogMutex());
    MinimumLevel() = level;
}

void WriteLog(const LogRecord& record) {
    LogSink sink;
    {
        std::lock_guard<std::mutex> lock(LogMutex());
        if (record.level < MinimumLevel()) {
            return;
        }
        sink = CurrentSink();
    }
    if (sink) {
        sink(record);
        return;
    }
    DefaultLogger().log(
        spdlog::source_loc{record.source.file, record.source.line, record.source.func},
        ToSpdlogLevel(record.level),
        record.message);
}

}  // namespace sparrow
