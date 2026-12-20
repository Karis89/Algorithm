#include "evaluation/metrics.h"

namespace jigsaw {
Metrics evaluate(const Layout& layout, const Layout& truth, int rows, int cols) {
    const int n = checked_count(rows, cols);
    check_layout(layout, n);
    check_layout(truth, n);
    std::vector<int> pos(n);
    for (int i = 0; i < n; ++i) pos[truth[i]] = i;

    int matches = 0, edges = 0;
    for (int i = 0; i < n; ++i) {
        const int j = pos[layout[i]];
        if (i == j) ++matches;
        if (i % cols + 1 < cols && j % cols + 1 < cols &&
            pos[layout[i + 1]] == j + 1) ++edges;
        if (i + cols < n && pos[layout[i + cols]] == j + cols) ++edges;
    }
    const int total = 2 * n - rows - cols;
    // 1x1 的唯一合法布局没有接缝，约定邻接准确率为 1。
    return {double(matches) / n, total ? double(edges) / total : 1.0, matches == n};
}
}
