#ifndef SPLOG_H
#define SPLOG_H

#include <Sparrow/Foundation/Log.h>

namespace spe{
    //日志管理类 (kept for source compatibility; logging now routes through the
    // Sparrow foundation facade instead of spdlog directly).
    class SpLog{
    public:
        SpLog() = delete;
        SpLog(const SpLog&) = delete;
        SpLog& operator=(const SpLog&) = delete;
        static void Init();
        static SpLog* GetLoggerInstance(){
            return &sLoggerInstance;
        }
    private:
        static SpLog sLoggerInstance;
    };
}

// Backwards-compatible macros forwarding to the Sparrow foundation facade.
#define SpLogTrace(...)    SP_LOG_TRACE(__VA_ARGS__)
#define SpLogDebug(...)    SP_LOG_DEBUG(__VA_ARGS__)
#define SpLogInfo(...)     SP_LOG_INFO(__VA_ARGS__)
#define SpLogWarning(...)  SP_LOG_WARNING(__VA_ARGS__)
#define SpLogError(...)    SP_LOG_ERROR(__VA_ARGS__)

#endif
