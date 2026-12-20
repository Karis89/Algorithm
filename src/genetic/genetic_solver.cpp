#include "genetic/genetic_solver.h"

namespace jigsaw {
Solution solve_genetic(const CostMatrix&, const SolverConfig&) {
    // TODO(C1) 随机种群、锦标赛选择、普通排列交叉、精英保留、逐代记录。
    throw NotImplemented("ga");
}

Solution solve_improved_genetic(const CostMatrix&, const SolverConfig&,
                                const std::vector<Layout>& /*initial*/) {
    // TODO(C2) 三阶段区域生长交叉，见 docs/references.md 文献 [1] 算法 2。
    // TODO(C3) 可选引入初始布局及变异，检查每块只出现一次。
    throw NotImplemented("region-ga");
}
}
