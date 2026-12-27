#pragma once

#include "rotation/edge_matrix.h"

namespace jigsaw::rotation {
struct Frame {
    int generation;
    double elapsed_ms, best_cost, mean_cost;
    OrientedLayout best;
    int evaluated;
};
struct Result {
    OrientedLayout layout;
    std::vector<Frame> history;
    bool timed_out = false;
};
Result greedy(const EdgeMatrix& cost, const SolverConfig& cfg, bool multi);
struct GraphStep {
    int merges;
    OrientedLayout region; // 当前最大区域居中显示，未放置格子的 id 为 -1
};
Result graph(const EdgeMatrix& cost, const SolverConfig& cfg,
             std::vector<GraphStep>* trace = nullptr);
enum class Init { Random, GreedyMixed, Mixed };
Result genetic(const EdgeMatrix& cost, const SolverConfig& cfg, Init init);
// 保留原来的布尔接口，true 对应 8571b70 的贪心混合初始化。
inline Result genetic(const EdgeMatrix& cost, const SolverConfig& cfg, bool mixed) {
    return genetic(cost,cfg,mixed ? Init::GreedyMixed : Init::Random);
}
}
