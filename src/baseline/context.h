#pragma once

#include "core/adjacency.h"

namespace jigsaw::assembly {
// The evidence matrix is local to the initial assembly. Never overwrite A's
// edge costs: every final layout is still priced with the original matrix.
struct Evidence {
    int n;
    std::vector<double> weight;
    explicit Evidence(int count):n(count),weight(2*count*count) {}
    double& at(int a,int b,int d) {
        return weight[(d/2*n+((d&1)?b:a))*n+((d&1)?a:b)];
    }
    double at(int a,int b,int d) const {
        return weight[(d/2*n+((d&1)?b:a))*n+((d&1)?a:b)];
    }
};
bool refine(Evidence& affinity,Evidence& support,const CostMatrix& cost,
            const SolverConfig& cfg,const Timer& timer,bool sharp);
}
