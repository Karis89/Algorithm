#pragma once

#include "core/adjacency.h"
#include <random>

namespace jigsaw::genetic {
using Rng = std::mt19937;

inline int pick(Rng& rng, int n) {
    return std::uniform_int_distribution<int>(0, n - 1)(rng);
}

// 内部算子约定输入已通过排列检查。空布局仅表示交叉中途超时。
Layout order_child(const Layout& a, const Layout& b, Rng& rng);
Layout region_child(const Layout& a, const Layout& b, const CostMatrix& cost,
                    const Choices& nearest, const SolverConfig& cfg, Rng& rng, const Timer& timer);
double swap_delta(const Layout& p, int i, int j, const CostMatrix& cost, const SolverConfig& cfg);
void improve(Layout& p, const CostMatrix& cost, const Choices& nearest,
             const SolverConfig& cfg, const Timer& timer);
}
