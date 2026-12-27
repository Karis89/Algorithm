#include "rotation/edge_matrix.h"
#include <cmath>
#include <limits>

namespace jigsaw::rotation {
namespace {
struct Strip { Pixel outer, inner; };

// 顺时针遍历物理边，内侧一行或一列用于跨缝外推。
Strip extract(const Piece& t, int side, int k) {
    const int s = t.size;
    int index, step;
    switch (side) {
        case North: index = k; step = s; break;
        case East: index = k*s+s-1; step = -1; break;
        case South: index = s*s-1-k; step = -s; break;
        default: index = (s-1-k)*s; step = 1; break;
    }
    return {t.pixels[index], t.pixels[index+step]};
}

double seam(const Strip* a, const Strip* b, int n, double lambda) {
    double color = 0, gradient = 0;
    auto channel = [&](int u, int v, int w, int z) {
        int diff = v-w, forward = 2*v-u-w, backward = 2*w-z-v;
        color += diff*diff;
        gradient += forward*forward + backward*backward;
    };
    for (int k = 0; k < n; ++k) {
        const auto& x = a[k];
        const auto& y = b[n-1-k];
        channel(x.inner.r,x.outer.r,y.outer.r,y.inner.r);
        channel(x.inner.g,x.outer.g,y.outer.g,y.inner.g);
        channel(x.inner.b,x.outer.b,y.outer.b,y.inner.b);
    }
    return (1-lambda)*color + lambda*0.5*gradient;
}
}

EdgeMatrix::EdgeMatrix(const Puzzle& puzzle, double lambda)
    : count_(checked_count(puzzle.rows, puzzle.cols)) {
    const int n = 4 * count_, s = puzzle.piece_size;
    if (!(lambda >= 0 && lambda <= 1) || s < 2 || s > 16384 ||
        puzzle.pieces.size() != static_cast<size_t>(count_))
        throw std::invalid_argument("Invalid edge matrix input");
    std::vector<Strip> strips;
    for (int i = 0; i < count_; ++i) {
        const auto& tile = puzzle.pieces[i];
        if (tile.id != i || tile.size != s || tile.pixels.size() != static_cast<size_t>(s*s))
            throw std::invalid_argument("Invalid physical edge");
        for (int d = 0; d < 4; ++d)
            for (int k = 0; k < s; ++k) strips.push_back(extract(tile, d, k));
    }
    // 对称矩阵只存下三角。同一块的任意两条边之间都禁止连接。
    const double inf = std::numeric_limits<double>::infinity();
    values_.reserve(static_cast<size_t>(n)*(n+1)/2);
    nearest_.assign(n, -1);
    std::vector<double> low(n, inf), second(n, inf);
    auto offer = [&](int a, int b, double v) {
        if (v < low[a]) {
            second[a] = low[a];
            low[a] = v;
            nearest_[a] = b;
        } else if (v < second[a]) second[a] = v;
    };
    for (int a = 0; a < n; ++a) for (int b = 0; b <= a; ++b) {
        if (a/4 == b/4) {
            values_.push_back(inf);
            continue;
        }
        double v = seam(&strips[a*s], &strips[b*s], s, lambda);
        values_.push_back(v);
        offer(a,b,v);
        offer(b,a,v);
    }
    gap_.resize(n);
    for (int i = 0; i < n; ++i) if (std::isfinite(second[i]) && second[i] > 0)
        gap_[i] = (second[i]-low[i])/second[i];
}

double score(const OrientedLayout& p, const EdgeMatrix& cost, const SolverConfig& cfg) {
    if (checked_count(cfg.rows,cfg.cols) != cost.size()) throw std::invalid_argument("Grid mismatch");
    check(p, cost.size());
    double total = 0;
    for (int i = 0; i < cost.size(); ++i) for (int d : {East, South}) {
        int j = adjacent(i,d,cfg.rows,cfg.cols);
        if (j >= 0) total += cost.between(p[i],p[j],d);
    }
    return total;
}
}
