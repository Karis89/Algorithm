#pragma once
#include "core/cost_matrix.h"

namespace jigsaw {
CostMatrix compute_ssd(const Puzzle& puzzle);
CostMatrix compute_gradient(const Puzzle& puzzle);
CostMatrix compute_fusion(const Puzzle& puzzle, double lambda);
}
