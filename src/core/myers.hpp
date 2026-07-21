#pragma once
// myers.hpp — Eugene W. Myers' O(ND) Difference Algorithm

#include <string>
#include <vector>

namespace diff {

enum class EditType {
    Keep,
    Insert,
    Delete
};

struct Edit {
    EditType type;
    std::string line;
};

/// Compute the shortest edit script to turn `old_lines` into `new_lines`.
[[nodiscard]] std::vector<Edit> myers_diff(const std::vector<std::string>& old_lines,
                                           const std::vector<std::string>& new_lines);

} // namespace diff
