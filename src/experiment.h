#pragma once
#include "core/solver.h"

struct Options {
    jigsaw::SolverConfig config;
    std::string image, fixture, matcher, solver = "demo";
    std::string init = "random";
    std::string output = "results/demo";
    std::uint32_t shuffle_seed = 17;
    bool rotate = false;
    std::uint32_t rotation_seed = 29;
    double lambda = 0.5;
};

void run_experiment(const Options& options);
