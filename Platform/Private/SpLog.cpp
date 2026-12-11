#include "SpLog.h"

#include <Sparrow/Foundation/Log.h>

namespace spe{

    SpLog SpLog::sLoggerInstance{};

    void SpLog::Init() {
        // Preserve the old spdlog default of trace-level logging so that the
        // existing SpLogTrace/SpLogDebug call sites keep emitting through the
        // Foundation facade (whose default minimum level is Info).
        sparrow::SetMinimumLogLevel(sparrow::LogLevel::Trace);
    }
}
