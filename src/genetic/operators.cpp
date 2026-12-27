#include "operators.h"

namespace jigsaw::genetic {
Layout order_child(const Layout& a, const Layout& b, Rng& rng) {
    const int n = static_cast<int>(a.size());
    int l = pick(rng, n), r = pick(rng, n);
    if (l > r) std::swap(l, r);
    Layout child(n, -1);
    std::vector<bool> used(n);
    for (int i = l; i <= r; ++i) {
        child[i] = a[i];
        used[a[i]] = true;
    }
    // OX：从保留区间的右端开始，循环读取另一父代并填入空位。
    int dest = (r + 1) % n;
    for (int k = 1; k <= n; ++k) {
        int id = b[(r + k) % n];
        if (used[id]) continue;
        child[dest] = id;
        dest = (dest + 1) % n;
    }
    return child;
}

namespace {
struct Border {
    int from, direction, cell;
};

Layout inverse(const Layout& p) {
    Layout pos(p.size());
    for (int i = 0; i < static_cast<int>(p.size()); ++i) pos[p[i]] = i;
    return pos;
}
}

Layout region_child(const Layout& a, const Layout& b, const CostMatrix& cost,
                    const Choices& best, const SolverConfig& cfg, Rng& rng, const Timer& timer) {
    const int n = cost.size(), w = cfg.cols, h = cfg.rows;
    const auto pa = inverse(a), pb = inverse(b);
    // 种子位于扩展画布的中心，预留一圈哨兵。区域可向左、上自由扩展。
    const int stride = 2 * w + 1;
    Layout board(stride * (2 * h + 1), -1);
    int left = w, right = w, top = h, bottom = h;
    std::vector<bool> used(n);
    std::vector<Border> frontier;
    auto place = [&](int cell, int id) {
        board[cell] = id;
        used[id] = true;
        const int x = cell % stride, y = cell / stride;
        left = std::min(left, x);
        right = std::max(right, x);
        top = std::min(top, y);
        bottom = std::max(bottom, y);
        for (int d = 0; d < 4; ++d) {
            const int next = cell + dx[d] + stride * dy[d];
            if (board[next] == -1) frontier.push_back({id, d, next});
        }
    };
    auto blocked = [&](Border f) {
        const int x = f.cell % stride, y = f.cell / stride;
        return board[f.cell] != -1 || std::max(right, x) - std::min(left, x) >= w ||
               std::max(bottom, y) - std::min(top, y) >= h;
    };
    place(h * stride + w, pick(rng, n));
    struct Proposal { int cell, id; };
    std::vector<Proposal> agreed, mutual;
    std::bernoulli_distribution mutate(cfg.mutation_rate);
    for (int count = 1; count < n; ++count) {
        if (timer.expired(cfg)) return {};
        // 已占用或超出包围盒约束的边界永远不会再次合法。
        frontier.erase(std::remove_if(frontier.begin(), frontier.end(), blocked), frontier.end());
        if (frontier.empty()) throw std::logic_error("Region lost all feasible borders");
        agreed.clear();
        mutual.clear();
        for (auto f : frontier) {
            const int id = f.from, d = f.direction;
            const int x = neighbor(pa[id], d, h, w), y = neighbor(pb[id], d, h, w);
            const int u = x < 0 ? -1 : a[x], v = y < 0 ? -1 : b[y];
            if (u >= 0 && u == v && !used[u]) agreed.push_back({f.cell, u});
            const int k = best[id][d].id;
            if (k >= 0 && !used[k] && (k == u || k == v) && best[k][d ^ 1].id == id)
                mutual.push_back({f.cell, k});
        }
        auto random_unused = [&]() {
            int rank = pick(rng, n - count);
            for (int i = 0; i < n; ++i) if (!used[i] && rank-- == 0) return i;
            throw std::logic_error("No unused piece");
        };
        if (!agreed.empty()) {
            const auto p = agreed[pick(rng, static_cast<int>(agreed.size()))];
            place(p.cell, mutate(rng) ? random_unused() : p.id);
        } else if (!mutual.empty()) {
            const auto p = mutual[pick(rng, static_cast<int>(mutual.size()))];
            place(p.cell, p.id);
        } else {
            const auto f = frontier[pick(rng, static_cast<int>(frontier.size()))];
            int chosen = -1;
            if (mutate(rng)) chosen = random_unused();
            else {
                double low = std::numeric_limits<double>::infinity();
                for (int i = 0; i < n; ++i) if (!used[i]) {
                    const double value = edge(cost, f.from, i, f.direction);
                    if (value < low) { low = value; chosen = i; }
                }
            }
            if (chosen < 0) throw std::logic_error("Missing finite edge");
            place(f.cell, chosen);
        }
    }
    Layout child(n);
    for (int i = 0; i < n; ++i) child[i] = board[(top + i / w) * stride + left + i % w];
    return child;
}

double swap_delta(const Layout& p, int i, int j, const CostMatrix& cost, const SolverConfig& cfg) {
    if (i == j) return 0;
    auto after = [&](int k) { return p[k == i ? j : k == j ? i : k]; };
    double delta = 0;
    for (int k : {i, j}) {
        for (int d = 0; d < 4; ++d) {
            int q = neighbor(k, d, cfg.rows, cfg.cols);
            // 相邻两格之间的公共接缝只从 i 一侧计入。
            if (q < 0 || (k == j && q == i)) continue;
            delta += edge(cost, after(k), after(q), d) - edge(cost, p[k], p[q], d);
        }
    }
    return delta;
}

void improve(Layout& p, const CostMatrix& cost, const Choices& best,
             const SolverConfig& cfg, const Timer& timer) {
    const int n = cost.size();
    if (n < 2 || timer.expired(cfg)) return;
    // 相对于该方向最优接缝的损失，按实际邻居数平均，避免边角天然少计。
    std::vector<std::pair<double, int>> suspects;
    for (int i = 0; i < n; ++i) {
        double loss = 0;
        int degree = 0;
        for (int d = 0; d < 4; ++d) {
            int j = neighbor(i, d, cfg.rows, cfg.cols);
            if (j < 0) continue;
            double value = edge(cost, p[i], p[j], d);
            if (value > 0) loss += (value - best[p[i]][d].first) / value;
            ++degree;
        }
        suspects.emplace_back(-loss / degree, i);
    }
    const int limit = std::min(n, 3);
    std::partial_sort(suspects.begin(), suspects.begin() + limit, suspects.end());
    int a = -1, b = -1;
    double lowest = 0;
    for (int k = 0; k < limit; ++k) {
        const int i = suspects[k].second;
        for (int j = 0; j < n; ++j) {
            if ((j & 63) == 0 && timer.expired(cfg)) return;
            const double delta = swap_delta(p, i, j, cost, cfg);
            if (delta < lowest) { lowest = delta; a = i; b = j; }
        }
    }
    if (a >= 0) std::swap(p[a], p[b]);
}
}
