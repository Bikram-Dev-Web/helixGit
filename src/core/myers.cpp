// myers.cpp — Eugene W. Myers' O(ND) Difference Algorithm

#include "myers.hpp"

#include <algorithm>

namespace diff {

std::vector<Edit> myers_diff(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    int n = static_cast<int>(a.size());
    int m = static_cast<int>(b.size());
    int max_d = n + m;
    
    if (n == 0 && m == 0) return {};
    
    // V array covers -max_d to max_d. Offset by max_d to allow negative indexing.
    std::vector<int> v(2 * max_d + 1, 0);
    std::vector<std::vector<int>> trace;
    
    bool found = false;
    for (int d = 0; d <= max_d; ++d) {
        trace.push_back(v);
        
        for (int k = -d; k <= d; k += 2) {
            int x, y;
            bool down = (k == -d || (k != d && v[k - 1 + max_d] < v[k + 1 + max_d]));
            
            if (down) {
                x = v[k + 1 + max_d];
            } else {
                x = v[k - 1 + max_d] + 1;
            }
            
            y = x - k;
            
            // Follow snake (diagonal)
            while (x < n && y < m && a[x] == b[y]) {
                x++;
                y++;
            }
            
            v[k + max_d] = x;
            
            if (x >= n && y >= m) {
                trace.back() = v; // save final state
                found = true;
                break;
            }
        }
        if (found) break;
    }
    
    // Backtrack
    std::vector<Edit> edits;
    int x = n, y = m;
    for (int d = static_cast<int>(trace.size()) - 1; d >= 0; --d) {
        int k = x - y;
        const auto& v_prev = (d == 0) ? std::vector<int>(2 * max_d + 1, 0) : trace[d - 1];
        
        bool down = (k == -d || (k != d && v_prev[k - 1 + max_d] < v_prev[k + 1 + max_d]));
        
        int prev_k = down ? k + 1 : k - 1;
        int prev_x = v_prev[prev_k + max_d];
        int prev_y = prev_x - prev_k;
        
        // Snake (diagonal)
        while (x > prev_x && y > prev_y) {
            edits.push_back({EditType::Keep, a[x - 1]});
            x--;
            y--;
        }
        
        // Move (vertical/horizontal)
        if (d > 0) {
            if (down) {
                edits.push_back({EditType::Insert, b[prev_y]});
                y--;
            } else {
                edits.push_back({EditType::Delete, a[prev_x]});
                x--;
            }
        }
    }
    
    // Catch any leading snake before the first move
    while (x > 0 && y > 0) {
        edits.push_back({EditType::Keep, a[x - 1]});
        x--;
        y--;
    }
    
    std::reverse(edits.begin(), edits.end());
    return edits;
}

} // namespace diff
