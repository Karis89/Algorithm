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
Result genetic(const EdgeMatrix& cost, const SolverConfig& cfg, bool mixed);
}
