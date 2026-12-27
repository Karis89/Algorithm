#pragma once

#include "rotation/oriented_puzzle.h"

namespace jigsaw::rotation {
class EdgeMatrix {
public:
    EdgeMatrix(const Puzzle& puzzle, double lambda);
    int size() const { return count_; }
    double operator()(int a, int b) const {
        if (a < b) std::swap(a, b);
        if (b < 0 || a >= 4 * count_) throw std::invalid_argument("Invalid edge index");
        return values_[static_cast<std::size_t>(a) * (a + 1) / 2 + b];
    }
    double between(Placement a, Placement b, int direction) const {
        return (*this)(face(a, direction), face(b, direction ^ 2));
    }
    int nearest(int edge) const { return nearest_.at(edge); }
    double confidence(int edge) const { return gap_.at(edge); }
private:
    int count_;
    std::vector<double> values_, gap_;
    std::vector<int> nearest_;
};

double score(const OrientedLayout& p, const EdgeMatrix& cost, const SolverConfig& cfg);
}
