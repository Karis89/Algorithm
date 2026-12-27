#include "operators.h"

namespace jigsaw::rotation {
namespace {
struct Border {
    int cell, direction, physical;
};
struct Candidate {
    int cell;
    Placement tile;
};
}

OrientedLayout crossover(const OrientedLayout& a, const OrientedLayout& b,
                         const EdgeMatrix& cost, const SolverConfig& cfg,
                         Rng& rng, const Timer& timer) {
    const int h = cfg.rows, w = cfg.cols, n = cost.size();
    const auto pa = contacts(a,h,w), pb = contacts(b,h,w);
    const int stride = 2*w+1;
    OrientedLayout board(stride*(2*h+1));
    const int step[] = {-stride,1,stride,-1};
    std::vector<bool> used(n);
    std::vector<Border> frontier;
    int left = w, right = w, top = h, bottom = h;
    auto place = [&](int cell, Placement t) {
        board[cell] = t;
        used[t.id] = true;
        const int x = cell % stride, y = cell / stride;
        left = std::min(left,x);
        right = std::max(right,x);
        top = std::min(top,y);
        bottom = std::max(bottom,y);
        for (int d = 0; d < 4; ++d) {
            int next = cell + step[d];
            if (board[next].id < 0) frontier.push_back({next,d,face(t,d)});
        }
    };
    auto blocked = [&](Border f) {
        int x = f.cell % stride, y = f.cell / stride;
        return board[f.cell].id >= 0 || std::max(right,x)-std::min(left,x) >= w ||
               std::max(bottom,y)-std::min(top,y) >= h;
    };
    // 保持第一父代的种子朝向，以免把长方形区域横竖互换后无法装入。
    place(h*stride+w,a[pick(rng,n)]);
    std::vector<Candidate> agreed, mutual;
    for (int count = 1; count < n; ++count) {
        if (timer.expired(cfg)) return {};
        frontier.erase(std::remove_if(frontier.begin(),frontier.end(),blocked),frontier.end());
        if (frontier.empty()) throw std::logic_error("No feasible rotation frontier");
        agreed.clear();
        mutual.clear();
        for (auto f : frontier) {
            const int e = f.physical, k = cost.nearest(e);
            // 方向由接入的物理边唯一决定。整块旋转不改变父代连接表。
            if (pa[e] >= 0 && pa[e] == pb[e] && !used[pa[e]/4])
                agreed.push_back({f.cell,facing(pa[e],f.direction ^ 2)});
            if (k >= 0 && !used[k/4] && (k == pa[e] || k == pb[e]) && cost.nearest(k) == e)
                mutual.push_back({f.cell,facing(k,f.direction ^ 2)});
        }
        if (!agreed.empty() || !mutual.empty()) {
            const auto& options = agreed.empty() ? mutual : agreed;
            const auto& next = options[pick(rng,static_cast<int>(options.size()))];
            place(next.cell,next.tile);
            continue;
        }

        // 没有父代支持时，先扩展互选且区分度高的边，避免一开始就沿外框拼接。
        // 对选中的空位，候选必须同时接受所有已放邻居的检验。
        int cell = -1;
        double high = -1;
        const int offset = pick(rng,static_cast<int>(frontier.size()));
        for (size_t i = 0; i < frontier.size(); ++i) {
            auto f = frontier[(i+offset)%frontier.size()];
            int e = f.physical, k = cost.nearest(e);
            double priority = 0;
            if (k >= 0 && !used[k/4]) {
                priority = cost.confidence(e);
                if (cost.nearest(k) == e) priority += 1 + cost.confidence(k);
            }
            if (priority > high) { high = priority; cell = f.cell; }
        }
        int dirs[4], degree = 0;
        for (int d = 0; d < 4; ++d)
            if (board[cell+step[d]].id >= 0) dirs[degree++] = d;
        double low = std::numeric_limits<double>::infinity();
        Placement next;
        for (int id = 0; id < n; ++id) if (!used[id]) {
            for (int r = 0; r < 4; ++r) {
                double value = 0;
                for (int j = 0; j < degree; ++j) {
                    const int d = dirs[j];
                    value += cost.between({id,r},board[cell+step[d]],d);
                }
                if (value < low) { low = value; next = {id,r}; }
            }
        }
        place(cell,next);
    }
    OrientedLayout child(n);
    for (int i = 0; i < n; ++i) child[i] = board[(top+i/w)*stride+left+i%w];
    check(child,n);
    return child;
}
}
