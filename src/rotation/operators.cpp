#include "operators.h"

namespace jigsaw::rotation {
// 计算在 i、j 两处替换后的增量，i == j 表示只转动一块，采用 a。
double delta(const OrientedLayout& p, int i, Placement a, int j, Placement b,
             const EdgeMatrix& cost, const SolverConfig& cfg) {
    double diff = 0;
    auto after = [&](int k) { return k == i ? a : k == j ? b : p[k]; };
    for (int k : {i,j}) {
        for (int d = 0; d < 4; ++d) {
            int other = adjacent(k,d,cfg.rows,cfg.cols);
            if (other < 0 || (k == j && other == i)) continue;
            diff += cost.between(after(k),after(other),d) - cost.between(p[k],p[other],d);
        }
        if (i == j) break;
    }
    return diff;
}

namespace {
struct Move {
    double change;
    int i = -1, j = -1;
    Placement a{}, b{};
    void apply(OrientedLayout& p) const {
        if (i >= 0) { p[i] = a; p[j] = b; }
    }
};

void consider_swap(Move& best, const OrientedLayout& p, int i, int j,
                   const EdgeMatrix& cost, const SolverConfig& cfg) {
    for (int r = 0; r < 4; ++r) for (int s = 0; s < 4; ++s) {
        Placement a{p[j].id,r}, b{p[i].id,s};
        double v = delta(p,i,a,j,b,cost,cfg);
        if (v < best.change) best = {v,i,j,a,b};
    }
}
}

void mutate(OrientedLayout& p, const EdgeMatrix& cost, const SolverConfig& cfg, Rng& rng) {
    int i = pick(rng,cost.size());
    int kind = cost.size() == 1 ? 0 : pick(rng,3);
    if (kind == 0) {
        p[i].rotation = (p[i].rotation+1+pick(rng,3))%4;
        return;
    }
    int j = pick(rng,cost.size()-1);
    if (j >= i) ++j;
    if (kind == 1) std::swap(p[i],p[j]);
    else {
        Move best{std::numeric_limits<double>::infinity()};
        consider_swap(best,p,i,j,cost,cfg);
        best.apply(p);
    }
}

void improve(OrientedLayout& p, const EdgeMatrix& cost, const SolverConfig& cfg,
             const Timer& timer) {
    const int n = cost.size();
    if (n < 2) return;
    // 先顺序扫一遍，每次只接受降代价的旋转。
    for (int i = 0; i < n; ++i) {
        if ((i & 63) == 0 && timer.expired(cfg)) return;
        double low = 0;
        Placement chosen = p[i];
        for (int r = 0; r < 4; ++r) if (r != p[i].rotation) {
            Placement a{p[i].id,r};
            double v = delta(p,i,a,i,a,cost,cfg);
            if (v < low) { low = v; chosen = a; }
        }
        p[i] = chosen;
    }
    // 再以实际代价相对最近邻的损失定位可疑块。每个候选交换试 16 种朝向。
    std::vector<std::pair<double,int>> suspects;
    for (int i = 0; i < n; ++i) {
        int degree = 0;
        double loss = 0;
        for (int d = 0; d < 4; ++d) {
            int j = adjacent(i,d,cfg.rows,cfg.cols);
            if (j < 0) continue;
            ++degree;
            int e = face(p[i],d);
            double value = cost(e,face(p[j],d ^ 2));
            if (value > 0) loss += (value-cost(e,cost.nearest(e)))/value;
        }
        if (loss > 0) suspects.emplace_back(-loss/degree,i);
    }
    int limit = std::min(3,static_cast<int>(suspects.size()));
    std::partial_sort(suspects.begin(),suspects.begin()+limit,suspects.end());
    Move best{0};
    for (int k = 0; k < limit; ++k) for (int j = 0; j < n; ++j) {
        if ((j & 31) == 0 && timer.expired(cfg)) return;
        int i = suspects[k].second;
        if (i != j) consider_swap(best,p,i,j,cost,cfg);
    }
    best.apply(p);
}
}
