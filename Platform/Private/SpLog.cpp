#include "SpLog.h"

namespace spe{

    SpLog SpLog::sLoggerInstance{};

    void SpLog::Init() {
        // No-op: the Sparrow foundation default sink is initialized lazily on
        // first use, so there is no spdlog configuration to perform here.
    }
}
