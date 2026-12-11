#include <Sparrow/Foundation/Error.h>
#include <Sparrow/Foundation/Result.h>

#include "../TestSupport/TestHarness.h"

#include <memory>

SP_TEST(result_preserves_value_and_error_context) {
    sparrow::Result<int> ok{42};
    SP_CHECK(ok && ok.Value() == 42);
    auto error = sparrow::Error{sparrow::ErrorCode::InvalidArgument, "bad size"}.WithContext("CreateBuffer");
    sparrow::Result<int> failed{error};
    SP_CHECK(!failed && failed.ErrorValue().context == "CreateBuffer");
}
SP_TEST(result_moves_unique_value) {
    sparrow::Result<std::unique_ptr<int>> value{std::make_unique<int>(7)};
    auto moved = std::move(value).Value();
    SP_CHECK(*moved == 7);
}
