#include "baseline/baseline.h"

namespace jigsaw {
Solution solve_exhaustive(const CostMatrix&, const SolverConfig&) {
    // TODO(B1) 小规模递归枚举，先用六块算例核对最优值。注意规模保护。
    throw NotImplemented("exhaustive");
}

Solution solve_greedy(const CostMatrix&, const SolverConfig&) {
    // TODO(B2) 逐格填充，比较未使用候选与左、上邻居的代价和。
    throw NotImplemented("greedy");
}

Solution solve_multi_greedy(const CostMatrix&, const SolverConfig&) {
    // TODO(B3) 变换起点，按统一的 calculate_cost 比较结果。
    throw NotImplemented("multi-greedy");
}
}
