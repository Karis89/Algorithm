#include "baseline/baseline.h"
#include <chrono>
#include <cmath>
#include <limits>
#include <utility>

namespace jigsaw {
namespace {
using Clock = std::chrono::steady_clock;
constexpr double inf = std::numeric_limits<double>::infinity();

void validate(const CostMatrix& cost, const SolverConfig& cfg) {
    if (checked_count(cfg.rows, cfg.cols) != cost.size())
        throw std::invalid_argument("Cost matrix size mismatch");
    if (!std::isfinite(cfg.time_limit) || cfg.time_limit <= 0)
        throw std::invalid_argument("Expected positive time limit");
    cost.validate();
}

// 行优先放置时，只有左侧和上方已经确定。每条接缝只在第二块放入时计分。
double added_cost(const Layout& layout, int pos, int id, int cols, const CostMatrix& cost) {
    double sum = 0;
    if (pos % cols != 0) sum += cost.right(layout[pos - 1], id);
    if (pos >= cols) sum += cost.down(layout[pos - cols], id);
    return sum;
}

Layout fill_from(const CostMatrix& cost, int cols, int first) {
    const int n = cost.size();
    Layout layout(n);
    std::vector<bool> used(n);
    layout[0] = first;
    used[first] = true;
    for (int pos = 1; pos < n; ++pos) {
        int best = -1;
        double lowest = inf;
        for (int id = 0; id < n; ++id) {
            if (used[id]) continue;
            const double score = added_cost(layout, pos, id, cols, cost);
            if (best < 0 || score < lowest) {
                best = id;
                lowest = score;
            }
        }
        layout[pos] = best;
        used[best] = true;
    }
    return layout;
}
} // namespace

Solution solve_exhaustive(const CostMatrix& cost, const SolverConfig& cfg) {
    if (cost.size() > 9) throw std::invalid_argument("Exhaustive search limited to 9 pieces");
    validate(cost, cfg);
    const auto start = Clock::now();
    const int n = cost.size();
    Layout layout(n);
    std::vector<bool> used(n);
    Solution result;
    double lowest = inf;
    // 递归枚举所有排列，首个完整解之后才允许因超时退出。
    auto visit = [&](auto& self, int pos) -> void {
        if (pos == n) {
            const double score = calculate_cost(layout, cost, cfg.rows, cfg.cols);
            if (result.layout.empty() || score < lowest) {
                result.layout = layout;
                lowest = score;
            }
            result.timed_out = Clock::now() - start >= std::chrono::duration<double>(cfg.time_limit);
            return;
        }
        for (int id = 0; id < n && !result.timed_out; ++id) {
            if (used[id]) continue;
            layout[pos] = id;
            used[id] = true;
            self(self, pos + 1);
            used[id] = false;
        }
    };
    visit(visit, 0);
    return result;
}

Solution solve_greedy(const CostMatrix& cost, const SolverConfig& cfg) {
    validate(cost, cfg);
    const auto start = Clock::now();
    Solution result;
    result.layout = fill_from(cost, cfg.cols, 0);
    result.timed_out = Clock::now() - start >= std::chrono::duration<double>(cfg.time_limit);
    return result;
}

Solution solve_multi_greedy(const CostMatrix& cost, const SolverConfig& cfg) {
    validate(cost, cfg);
    const auto start = Clock::now();
    Solution result;
    double lowest = inf;
    // 乱序编号 0 不一定是左上角，让每块都尝试一次，再比较整幅图。
    for (int first = 0; first < cost.size(); ++first) {
        auto layout = fill_from(cost, cfg.cols, first);
        const double score = calculate_cost(layout, cost, cfg.rows, cfg.cols);
        if (result.layout.empty() || score < lowest) {
            result.layout = std::move(layout);
            lowest = score;
        }
        if (Clock::now() - start >= std::chrono::duration<double>(cfg.time_limit)) {
            result.timed_out = true;
            break;
        }
    }
    return result;
}
}
