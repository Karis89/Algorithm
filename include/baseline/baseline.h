#pragma once
#include "core/solver.h"

namespace jigsaw {
Solution solve_exhaustive(const CostMatrix& cost, const SolverConfig& config);
Solution solve_greedy(const CostMatrix& cost, const SolverConfig& config);
Solution solve_greedy_from(const CostMatrix& cost, const SolverConfig& config, int start);
Solution solve_multi_greedy(const CostMatrix& cost, const SolverConfig& config);
Solution solve_graph(const CostMatrix& cost, const SolverConfig& config);
}
