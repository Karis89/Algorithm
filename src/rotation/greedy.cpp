#include "operators.h"

namespace jigsaw::rotation {
OrientedLayout fill(const EdgeMatrix& cost, const SolverConfig& cfg, Placement start,
                    const Timer& timer) {
    OrientedLayout p{start};
    std::vector<bool> used(cost.size());
    used[start.id] = true;
    for (int i = 1; i < cost.size(); ++i) {
        if (timer.expired(cfg)) return {};
        double low = std::numeric_limits<double>::infinity();
        Placement chosen;
        for (int id = 0; id < cost.size(); ++id) if (!used[id]) {
            for (int r = 0; r < 4; ++r) {
                Placement b{id,r};
                double v = 0;
                if (i % cfg.cols) v += cost.between(p[i-1],b,East);
                if (i >= cfg.cols) v += cost.between(p[i-cfg.cols],b,South);
                if (v < low) { low = v; chosen = b; }
            }
        }
        used[chosen.id] = true;
        p.push_back(chosen);
    }
    return p;
}

Result greedy(const EdgeMatrix& cost, const SolverConfig& cfg, bool multi) {
    Timer timer;
    validate(cost,cfg);
    Result result;
    double low = std::numeric_limits<double>::infinity();
    const int starts = multi ? cost.size() : 1;
    for (int k = 0; k < 4*starts && !timer.expired(cfg); ++k) {
        auto p = fill(cost,cfg,{k/4,k%4},timer);
        if (p.empty()) break;
        double value = score(p,cost,cfg);
        if (value < low) { low = value; result.layout = std::move(p); }
    }
    if (result.layout.empty()) {
        // 极小的时间预算下连首个起点都没能完成，退回合法的乱序输入。
        for (int i = 0; i < cost.size(); ++i) result.layout.push_back({i,0});
    }
    result.timed_out = timer.expired(cfg);
    return result;
}
}
