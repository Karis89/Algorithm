#pragma once

#include "rotation/rotation_solver.h"
#include "core/adjacency.h"
#include <random>

namespace jigsaw::rotation {
using Rng = std::mt19937;
inline int pick(Rng& rng, int count) {
    return std::uniform_int_distribution<int>(0, count - 1)(rng);
}
inline void validate(const EdgeMatrix& cost, const SolverConfig& cfg) {
    if (checked_count(cfg.rows,cfg.cols) != cost.size() ||
        !std::isfinite(cfg.time_limit) || cfg.time_limit <= 0)
        throw std::invalid_argument("Invalid grid or time limit");
}
OrientedLayout fill(const EdgeMatrix&, const SolverConfig&, Placement start, const Timer&);
OrientedLayout crossover(const OrientedLayout&, const OrientedLayout&, const EdgeMatrix&,
                         const SolverConfig&, Rng&, const Timer&);
double delta(const OrientedLayout&, int i, Placement a, int j, Placement b,
             const EdgeMatrix&, const SolverConfig&);
void mutate(OrientedLayout&, const EdgeMatrix&, const SolverConfig&, Rng&);
void improve(OrientedLayout&, const EdgeMatrix&, const SolverConfig&, const Timer&);
}
