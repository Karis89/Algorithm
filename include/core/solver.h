#pragma once

#include "core/cost_matrix.h"
#include <stdexcept>

namespace jigsaw {
struct SolverConfig {
    int rows = 2, cols = 3;
    int population_size = 40;
    int generations = 50;
    double mutation_rate = 0.05;
    std::uint32_t seed = 42;
    double time_limit = 5.0; // 秒，只计算搜索
    bool local_search = false; // 区域交叉后做一次定向交换
};

struct Snapshot {
    int generation;
    double elapsed_ms;
    double mean_cost;
    Layout best; // 历史最优，便于离线回放
    int evaluated = 0; // 本代已评价的个体数（含精英），超时可能不足一代
};

struct Merge { int a,b,direction; };
struct Solution {
    Layout layout;
    std::vector<Snapshot> history;
    bool timed_out = false;
    std::vector<Merge> merges;
    // 总代价交给公共函数计算，避免旧缓存与布局不一致。
};

double calculate_cost(const Layout& layout, const CostMatrix& cost, int rows, int cols);

class NotImplemented : public std::logic_error {
public:
    explicit NotImplemented(const std::string& feature)
        : std::logic_error("Not implemented: " + feature) {}
};
} // namespace jigsaw
