#pragma once

namespace sparrow {

struct SourceLocation {
    const char* file;
    int line;
    const char* func;
};

}  // namespace sparrow
