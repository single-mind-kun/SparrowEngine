#include "../../Sample/SandBox/AssetRoot.h"

#include "../TestSupport/TestHarness.h"

#include <string>
#include <vector>

namespace {

using sparrow::sandbox::AssetRootCandidates;
using sparrow::sandbox::JoinPath;

SP_TEST(join_path_trims_separators) {
    SP_CHECK(JoinPath("bin", "assets") == "bin/assets");
    SP_CHECK(JoinPath("bin/", "assets") == "bin/assets");
    SP_CHECK(JoinPath("bin\\", "assets") == "bin/assets");
    SP_CHECK(JoinPath("bin", "/assets") == "bin/assets");
    SP_CHECK(JoinPath("", "assets") == "assets");
}

SP_TEST(join_path_supports_parent_component) {
    SP_CHECK(JoinPath(JoinPath("C:/app/bin", ".."), "assets") == "C:/app/bin/../assets");
}

SP_TEST(install_layout_is_preferred) {
    // exe in bin/, assets in the sibling assets/ -> root is the parent of bin/.
    const auto candidates = AssetRootCandidates("C:/app/bin", "");
    SP_CHECK(candidates.size() == 2);
    SP_CHECK(candidates[0] == "C:/app/bin/..");
    SP_CHECK(candidates[1] == "C:/app/bin");
}

SP_TEST(explicit_root_overrides_defaults) {
    const auto candidates = AssetRootCandidates("C:/app/bin", "D:/data");
    SP_CHECK(candidates.size() == 1);
    SP_CHECK(candidates[0] == "D:/data");
}

SP_TEST(empty_exe_dir_yields_cwd_fallback) {
    const auto candidates = AssetRootCandidates("", "");
    SP_CHECK(candidates.size() == 2);
    SP_CHECK(candidates[0] == "..");
    SP_CHECK(candidates[1] == "");
}

}  // namespace
