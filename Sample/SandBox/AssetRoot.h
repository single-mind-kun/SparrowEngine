#pragma once

#include <string>
#include <vector>

namespace sparrow::sandbox {

// Joins two path segments with a forward slash, trimming a trailing separator
// from `base` and a leading separator from `leaf`. Both '/' and '\\' are
// accepted as separators so Windows and POSIX inputs behave the same.
inline std::string JoinPath(std::string base, std::string leaf) {
    while (!base.empty() && (base.back() == '/' || base.back() == '\\')) {
        base.pop_back();
    }
    while (!leaf.empty() && (leaf.front() == '/' || leaf.front() == '\\')) {
        leaf.erase(leaf.begin());
    }
    if (base.empty()) {
        return leaf;
    }
    return base + "/" + leaf;
}

// Computes the ordered list of asset-root candidates.
//
// The asset root is the directory that *contains* the `assets/` tree: the
// renderer reads relative paths such as `assets/shaders/...` against it.
//
// When `explicitRoot` is non-empty (from `--asset-root`), it is the only
// candidate. Otherwise the install layout is preferred: `<exeDir>/..` (the
// executable lives in `bin/`, so assets live in the sibling `../assets`),
// followed by the build-tree layout `<exeDir>` (the executable and its
// `assets/` directory share the same `bin/<config>/` directory). Both are
// resolved against the executable directory, never the current working
// directory.
inline std::vector<std::string> AssetRootCandidates(const std::string& exeDir, const std::string& explicitRoot) {
    if (!explicitRoot.empty()) {
        return {explicitRoot};
    }
    return {
        JoinPath(exeDir, ".."),
        exeDir,
    };
}

}  // namespace sparrow::sandbox
