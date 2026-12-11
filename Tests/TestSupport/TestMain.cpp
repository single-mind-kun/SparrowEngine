#include "TestHarness.h"

#include <cstdio>
#include <vector>

int main() { return sparrow::test::RunAll(); }

namespace sparrow::test {
namespace {
struct Entry {
    const char* name;
    TestFn fn;
};

std::vector<Entry>& Registry() {
    static std::vector<Entry> registry;
    return registry;
}

int& FailureCount() {
    static int failures = 0;
    return failures;
}
}  // namespace

void Register(const char* name, TestFn fn) {
    Registry().push_back({name, fn});
}

void Check(bool value, const char* expression, const char* file, int line) {
    if (!value) {
        ++FailureCount();
        std::fprintf(stderr, "CHECK FAILED: %s (%s:%d)\n", expression, file, line);
    }
}

int RunAll() {
    for (const auto& entry : Registry()) {
        std::fprintf(stdout, "[ RUN  ] %s\n", entry.name);
        entry.fn();
    }
    const int failures = FailureCount();
    if (failures == 0) {
        std::fprintf(stdout, "[  OK  ] %zu test(s) passed.\n", Registry().size());
        return 0;
    }
    std::fprintf(stderr, "[FAILED] %d check(s) failed.\n", failures);
    return 1;
}
}  // namespace sparrow::test
