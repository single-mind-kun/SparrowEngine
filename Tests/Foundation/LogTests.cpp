#include <Sparrow/Foundation/Log.h>

#include "../TestSupport/TestHarness.h"

#include <vector>

SP_TEST(log_filters_and_preserves_source) {
    std::vector<sparrow::LogRecord> records;
    sparrow::SetLogSink([&](const auto& record){ records.push_back(record); });
    sparrow::SetMinimumLogLevel(sparrow::LogLevel::Warning);
    sparrow::WriteLog({sparrow::LogLevel::Info, "skip", {"a.cpp", 3, "f"}});
    sparrow::WriteLog({sparrow::LogLevel::Error, "boom 7", {"b.cpp", 9, "g"}});
    SP_CHECK(records.size() == 1 && records[0].source.line == 9);
}
