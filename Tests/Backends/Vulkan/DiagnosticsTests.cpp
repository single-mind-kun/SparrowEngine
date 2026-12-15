#include "VulkanDiagnostics.h"

#include "../../TestSupport/TestHarness.h"

#include <Sparrow/Foundation/Log.h>

#include <string>
#include <vector>

SP_TEST(validation_error_is_logged_and_counted) {
    std::vector<sparrow::LogRecord> records;
    sparrow::LogSink sink = [&records](const sparrow::LogRecord& record) { records.push_back(record); };
    sparrow::vulkan::VulkanDiagnostics diagnostics(sink);
    diagnostics.OnMessage(VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT, "bad layout");
    SP_CHECK(diagnostics.ErrorCount() == 1 && records[0].message.find("bad layout") != std::string::npos);
    SP_CHECK(records[0].level == sparrow::LogLevel::Error);
}

SP_TEST(warning_is_logged_without_error_count) {
    std::vector<sparrow::LogRecord> records;
    sparrow::LogSink sink = [&records](const sparrow::LogRecord& record) { records.push_back(record); };
    sparrow::vulkan::VulkanDiagnostics diagnostics(sink);
    diagnostics.OnMessage(VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT, VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT, "slow submit");
    SP_CHECK(diagnostics.ErrorCount() == 0 && records.size() == 1);
    SP_CHECK(records[0].level == sparrow::LogLevel::Warning);
}
