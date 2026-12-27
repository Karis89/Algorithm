#include "matching/matcher.h"
#include <cmath>
#include <stdexcept>

namespace jigsaw {
namespace {
double squared_rgb(int r, int g, int b) {
    return r * r + g * g + b * b;
}

// 沿一整条接缝比较。u、v 在 A 内，w 在 B 内，顺序为 u -> v | w。
double seam(const Piece& a, const Piece& b, bool right, double lambda) {
    const int side = a.size;
    const int step = right ? 1 : side; // 横向相邻差 1，纵向相邻差一行
    double color = 0, prediction = 0;
    for (int i = 0; i < side; ++i) {
        const int first = right ? i * side : i;
        const int last = first + (side - 1) * step;
        const Pixel u = a.pixels[last - step];
        const Pixel v = a.pixels[last];
        const Pixel w = b.pixels[first];
        // uint8_t 参与算术时提升为 int，保留负差值，不截断预测结果。
        color += squared_rgb(v.r - w.r, v.g - w.g, v.b - w.b);
        prediction += squared_rgb(2 * v.r - u.r - w.r, 2 * v.g - u.g - w.g,
                                  2 * v.b - u.b - w.b);
    }
    return (1 - lambda) * color + lambda * prediction;
}
} // namespace

CostMatrix compute_fusion(const Puzzle& puzzle, double lambda) {
    if (!std::isfinite(lambda) || lambda < 0 || lambda > 1)
        throw std::invalid_argument("Expected lambda in [0,1]");
    const int n = checked_count(puzzle.rows, puzzle.cols);
    const int side = puzzle.piece_size;
    if (side < 2 || side > 16384 || puzzle.pieces.size() != static_cast<std::size_t>(n))
        throw std::invalid_argument("Invalid puzzle dimensions");
    for (int i = 0; i < n; ++i) {
        const auto& tile = puzzle.pieces[i];
        if (tile.id != i || tile.size != side ||
            tile.pixels.size() != static_cast<std::size_t>(side * side))
            throw std::invalid_argument("Invalid square tile");
    }

    CostMatrix cost(n);
    for (const auto& a : puzzle.pieces) {
        for (const auto& b : puzzle.pieces) {
            if (a.id == b.id) continue; // 自己不能做自己的邻居，对角线保持无穷大
            cost.set_right(a.id, b.id, seam(a, b, true, lambda));
            cost.set_down(a.id, b.id, seam(a, b, false, lambda));
        }
    }
    cost.validate();
    return cost;
}

CostMatrix compute_ssd(const Puzzle& puzzle) { return compute_fusion(puzzle, 0); }
CostMatrix compute_gradient(const Puzzle& puzzle) { return compute_fusion(puzzle, 1); }
}
