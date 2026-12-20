#include "core/solver.h"
#include <cmath>
#include <limits>
#include <random>

namespace jigsaw {
CostMatrix::CostMatrix(int count)
    : n_(checked_count(1, count)),
      right_(n_ * n_, std::numeric_limits<double>::infinity()), down_(right_) {}

std::size_t CostMatrix::index(int a, int b) const {
    if (a < 0 || b < 0 || a >= n_ || b >= n_) throw std::out_of_range("Bad tile id");
    return static_cast<std::size_t>(a) * n_ + b;
}

double CostMatrix::right(int a, int b) const { return right_[index(a, b)]; }
double CostMatrix::down(int a, int b) const { return down_[index(a, b)]; }

void CostMatrix::set_right(int a, int b, double value) { right_[index(a, b)] = value; }
void CostMatrix::set_down(int a, int b, double value) { down_[index(a, b)] = value; }

void CostMatrix::validate() const {
    for (int a = 0; a < n_; ++a)
        for (int b = 0; b < n_; ++b)
            for (double d : {right(a, b), down(a, b)}) {
                if (a == b ? d != std::numeric_limits<double>::infinity()
                           : !std::isfinite(d) || d < 0)
                    throw std::invalid_argument("Missing or invalid edge cost");
            }
}

CostMatrix fixture_costs(const Sample& sample, const std::string& level, std::uint32_t seed) {
    const int cols = sample.puzzle.cols;
    const int n = checked_count(sample.puzzle.rows, cols);
    check_layout(sample.truth, n);
    if (level != "easy" && level != "normal" && level != "hard" && level != "flat")
        throw std::invalid_argument("Unknown fixture level");
    CostMatrix cost(n);
    std::mt19937 rng(seed);
    auto value = [&](bool adjacent) -> double {
        if (level == "flat") return 1;
        if (level == "easy") return adjacent ? 1 : 100;
        if (adjacent) return std::uniform_int_distribution<int>(1, level == "hard" ? 30 : 10)(rng);
        return std::uniform_int_distribution<int>(10, 100)(rng);
    };
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            const int a = sample.truth[i], b = sample.truth[j];
            cost.set_right(a, b, value(j == i + 1 && i / cols == j / cols));
            cost.set_down(a, b, value(j == i + cols));
        }
    return cost;
}

double calculate_cost(const Layout& p, const CostMatrix& cost, int rows, int cols) {
    const int n = checked_count(rows, cols);
    if (cost.size() != n) throw std::invalid_argument("Cost matrix size mismatch");
    check_layout(p, n);
    double sum = 0;
    for (int i = 0; i < n; ++i) {
        if (i % cols + 1 < cols) sum += cost.right(p[i], p[i + 1]);
        if (i + cols < n) sum += cost.down(p[i], p[i + cols]);
    }
    return sum;
}
} // namespace jigsaw
