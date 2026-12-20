#pragma once
#include "core/solver.h"

namespace jigsaw {
// 由主程序按需注入初始布局。C 无需链接或等待 B 的模块。
Solution solve_genetic(const CostMatrix& cost, const SolverConfig& config);
Solution solve_improved_genetic(const CostMatrix& cost, const SolverConfig& config,
                                const std::vector<Layout>& initial = {});
}
