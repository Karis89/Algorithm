#include "assembly.h"

namespace jigsaw::rotation::assembly {
namespace {
// edge 的顺时针或逆时针下一条物理边。经过接缝后继续同向取邻边，
// 三次跨缝再取一次邻边就得到 2×2 方块中应与起点相接的物理边。
int around(int edge, int step) {
    return edge/4*4 + (edge%4+step+4)%4;
}

struct Arc { int edge, link; };
using Fan = std::vector<std::vector<Arc>>;

// 对称归一化。若多条边都偏爱同一条边，降低该边对所有候选的影响。
void balance(std::vector<Link>& links, int count) {
    std::vector<double> sum(count);
    for (int pass = 0; pass < 3; ++pass) {
        std::fill(sum.begin(),sum.end(),0.);
        for (const auto& e : links) {
            sum[e.a] += e.weight;
            sum[e.b] += e.weight;
        }
        for (auto& e : links)
            e.weight /= std::sqrt(std::max(1e-80,sum[e.a]*sum[e.b]));
    }
}
}

std::vector<Link> refine(const EdgeMatrix& cost, const SolverConfig& cfg, const Timer& timer) {
    const int count = 4*cost.size();
    constexpr int limit = 8;
    // 只存两端都进入前 8 名的候选，避免按所有方向再复制多份代价矩阵。
    std::vector<std::vector<int>> top(count);
    std::vector<std::pair<double,int>> candidates;
    for (int a = 0; a < count; ++a) {
        if (timer.expired(cfg)) return {};
        candidates.clear();
        for (int b = 0; b < count; ++b)
            if (a/4 != b/4) candidates.emplace_back(cost(a,b),b);
        const int k = std::min(limit,static_cast<int>(candidates.size()));
        std::partial_sort(candidates.begin(),candidates.begin()+k,candidates.end());
        for (int i = 0; i < k; ++i) top[a].push_back(candidates[i].second);
    }
    Fan fan(count);
    std::vector<Link> links;
    for (int a = 0; a < count; ++a) for (int b : top[a]) {
        if (a >= b || std::find(top[b].begin(),top[b].end(),a) == top[b].end()) continue;
        const double ratio = std::sqrt((cost(a,cost.nearest(a))+1e-10) *
                                       (cost(b,cost.nearest(b))+1e-10)) / (cost(a,b)+1e-10);
        const int index = static_cast<int>(links.size());
        fan[a].push_back({b,index});
        fan[b].push_back({a,index});
        links.push_back({a,b,ratio*ratio*ratio,0});
    }
    balance(links,count);
    const auto base = links;
    std::vector<double> votes(count);
    for (int pass = 0; pass < 4; ++pass) {
        for (int a = 0; a < count; ++a) {
            if ((a&31) == 0 && timer.expired(cfg)) return {};
            for (auto arc : fan[a]) votes[arc.edge] = 0;
            for (int step : {-1,1}) {
                for (auto u : fan[around(a,step)]) {
                    for (auto v : fan[around(u.edge,step)]) {
                        if (v.edge/4 == a/4) continue;
                        const double uv = links[u.link].weight * links[v.link].weight;
                        for (auto b : fan[around(v.edge,step)]) {
                            if (b.edge/4 == u.edge/4 || b.edge/4 == a/4) continue;
                            votes[around(b.edge,step)] += uv * links[b.link].weight;
                        }
                    }
                }
            }
            for (auto arc : fan[a]) if (a < arc.edge)
                links[arc.link].support = votes[arc.edge];
        }
        for (std::size_t i = 0; i < links.size(); ++i)
            links[i].weight = base[i].weight * std::pow(0.002+links[i].support,0.65);
        balance(links,count);
    }
    return links;
}
}
