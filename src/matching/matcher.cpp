#include "matching/matcher.h"
#include "core/solver.h"

namespace jigsaw {
CostMatrix compute_ssd(const Puzzle&) {
    // TODO(A1) 对每对不同碎片计算向右、向下的 RGB 接缝平方误差。
    throw NotImplemented("ssd");
}

CostMatrix compute_gradient(const Puzzle&) {
    // TODO(A2) 用边界内侧两行或两列预测下一行或列。
    throw NotImplemented("gradient");
}

CostMatrix compute_fusion(const Puzzle&, double /*lambda*/) {
    // TODO(A3) 按 lambda 加权，检查 0 和 1 两个端点。
    throw NotImplemented("fusion");
}
}
