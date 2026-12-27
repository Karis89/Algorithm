#include "assembly.h"
#include <tuple>

namespace jigsaw::rotation::assembly {
// 从最大可信区域向外扩展。保留平移自由度，边界盒不能长过棋盘。
OrientedLayout grow(const Region& seed, const std::vector<Link>& links,
                    const EdgeMatrix& cost, const SolverConfig& cfg, const Timer& timer) {
    const int w = cfg.cols, h = cfg.rows, n = cost.size(), stride = 2*w+1;
    if (seed.width > w || seed.height > h) return {};
    const int step[] = {-stride,1,stride,-1};
    std::vector<std::vector<std::pair<int,double>>> support(4*n);
    for (auto e : links) {
        support[e.a].emplace_back(e.b,e.weight);
        support[e.b].emplace_back(e.a,e.weight);
    }
    OrientedLayout board(stride*(2*h+1));
    std::vector<bool> used(n), queued(board.size());
    std::vector<int> frontier;
    int left = w, top = h, right = w, bottom = h;
    auto place = [&](int i, Placement t) {
        board[i] = t;
        used[t.id] = true;
        left = std::min(left,i%stride);
        right = std::max(right,i%stride);
        top = std::min(top,i/stride);
        bottom = std::max(bottom,i/stride);
        for (int s : step) if (!queued[i+s] && board[i+s].id < 0) {
            frontier.push_back(i+s);
            queued[i+s] = true;
        }
    };
    auto blocked = [&](int i) {
        return board[i].id >= 0 || std::max(right,i%stride)-std::min(left,i%stride) >= w ||
               std::max(bottom,i/stride)-std::min(top,i/stride) >= h;
    };
    for (auto t : seed.tiles) place((h+t.y)*stride+w+t.x,t.piece);
    for (int k = static_cast<int>(seed.tiles.size()); k < n; ++k) {
        if (timer.expired(cfg)) return {};
        frontier.erase(std::remove_if(frontier.begin(),frontier.end(),blocked),frontier.end());
        int cell = -1;
        double high = -1;
        for (int i : frontier) {
            double priority = 0;
            int count = 0;
            for (int d = 0; d < 4; ++d) {
                const auto t = board[i+step[d]];
                if (t.id < 0) continue;
                ++count;
                double best = 0;
                for (auto [b,weight] : support[face(t,d^2)])
                    if (!used[b/4]) best = std::max(best,weight);
                priority += best;
            }
            priority = priority/count + 0.15*(count-1);
            if (priority > high) { high = priority; cell = i; }
        }
        if (cell < 0) throw std::logic_error("Empty rotation graph frontier");
        // 用所有相邻边共同投票。即使前 8 名已经用完，仍可按原代价补空。
        Placement choice;
        double low = std::numeric_limits<double>::infinity();
        for (int id = 0; id < n; ++id) if (!used[id]) {
            for (int r = 0; r < 4; ++r) {
                double value = 0;
                for (int d = 0; d < 4; ++d) {
                    const auto t = board[cell+step[d]];
                    if (t.id < 0) continue;
                    const int a = face(t,d^2), b = face({id,r},d);
                    double weight = 0;
                    for (auto [edge,v] : support[a]) if (b == edge) { weight = v; break; }
                    value += std::log((cost(a,b)+1)/(1e-5+weight));
                }
                if (value < low) { low = value; choice = {id,r}; }
            }
        }
        place(cell,choice);
    }
    OrientedLayout p(n);
    for (int i = 0; i < n; ++i) p[i] = board[(top+i/w)*stride+left+i%w];
    return p;
}

// 把整行或整列循环平移。加入首尾之间的虚拟接缝，切掉代价最高的一条。
void align(OrientedLayout& p, const EdgeMatrix& cost, const SolverConfig& cfg) {
    const int w = cfg.cols, h = cfg.rows;
    OrientedLayout shifted(p.size());
    for (int d : {East,South}) {
        const int length = d == East ? w : h;
        if (length == 1) continue;
        auto shift = [&](int i, int k) {
            return d == East ? i/w*w+(i%w+k)%w : (i+k*w)%cost.size();
        };
        std::vector<double> seams(length);
        for (int i = 0; i < cost.size(); ++i)
            seams[d == East ? i%w : i/w] += cost.between(p[i],p[shift(i,1)],d);
        const int cut = static_cast<int>(std::max_element(seams.begin(),seams.end())-seams.begin());
        if (seams[cut] <= seams.back()) continue;
        for (int i = 0; i < cost.size(); ++i) shifted[i] = p[shift(i,cut+1)];
        p.swap(shifted);
    }
}
}

namespace jigsaw::rotation {
namespace {
OrientedLayout preview(const assembly::Region& group, const SolverConfig& cfg) {
    const bool swap_axes = group.width > cfg.cols || group.height > cfg.rows;
    auto g = group.turned(swap_axes ? 1 : 0);
    OrientedLayout p(cfg.rows*cfg.cols);
    const int x = (cfg.cols-g.width)/2, y = (cfg.rows-g.height)/2;
    for (const auto& t : g.tiles) p[(y+t.y)*cfg.cols+x+t.x] = t.piece;
    return p;
}

OrientedLayout basic_graph(const EdgeMatrix& cost, const SolverConfig& cfg, const Timer& timer,
                           std::vector<GraphStep>* trace) {
    assembly::Components parts(cfg.rows,cfg.cols);
    using Match = std::tuple<bool,double,double,int,int>;
    std::vector<Match> order;
    for (int a = 0; a < 4*cost.size(); ++a) {
        const int b = cost.nearest(a);
        if (b < 0) continue;
        const bool mutual = cost.nearest(b) == a;
        if (mutual && a > b) continue;
        const double gap = mutual ? std::min(cost.confidence(a),cost.confidence(b)) : cost.confidence(a);
        order.emplace_back(!mutual,-gap,cost(a,b),a,b);
    }
    std::sort(order.begin(),order.end());
    int merges = 0;
    const int interval = (cost.size()+11)/12;
    for (const auto& e : order) {
        if (timer.expired(cfg)) return {};
        if (!parts.join(std::get<3>(e),std::get<4>(e))) continue;
        ++merges;
        if (trace && (merges == 1 || merges%interval == 0))
            trace->push_back({merges,preview(parts.largest(),cfg)});
    }
    if (trace && merges && trace->back().merges != merges)
        trace->push_back({merges,preview(parts.largest(),cfg)});
    return parts.pack(cost,cfg,timer);
}
}

Result graph(const EdgeMatrix& cost, const SolverConfig& cfg, std::vector<GraphStep>* trace) {
    Timer timer;
    validate(cost,cfg);
    Result best;
    double low = std::numeric_limits<double>::infinity();
    auto consider = [&](OrientedLayout p) {
        if (p.empty()) return;
        assembly::align(p,cost,cfg);
        const double value = score(p,cost,cfg);
        if (value < low) { low = value; best.layout = std::move(p); }
    };
    if (trace) trace->clear();
    if (!timer.expired(cfg)) consider(basic_graph(cost,cfg,timer,trace));
    if (cfg.rows > 1 && cfg.cols > 1 && !timer.expired(cfg)) {
        auto links = assembly::refine(cost,cfg,timer);
        // 分别按匹配权重、按方块支持度加权后扩展可靠区域。
        for (bool corroborate : {false,true}) {
            if (links.empty() || timer.expired(cfg)) break;
            auto rank = [&](const assembly::Link& e) {
                return corroborate ? e.weight*std::sqrt(0.001+e.support) : e.weight;
            };
            std::stable_sort(links.begin(),links.end(),[&](const auto& a, const auto& b) {
                return rank(a) > rank(b);
            });
            assembly::Components parts(cfg.rows,cfg.cols);
            std::size_t next = 0, previous = 0;
            for (double threshold : {0.95,0.7,0.4,0.1}) {
                while (next < links.size() && rank(links[next]) >= threshold && !timer.expired(cfg)) {
                    auto e = links[next++];
                    parts.join(e.a,e.b);
                }
                if (timer.expired(cfg)) break;
                const auto& seed = parts.largest();
                if (seed.tiles.size() == previous) continue;
                previous = seed.tiles.size();
                consider(assembly::grow(seed,links,cost,cfg,timer));
                if (cfg.rows != cfg.cols && !timer.expired(cfg))
                    consider(assembly::grow(seed.turned(1),links,cost,cfg,timer));
                if (previous == static_cast<std::size_t>(cost.size())) break;
            }
        }
    }
    if (best.layout.empty())
        for (int id = 0; id < cost.size(); ++id) best.layout.push_back({id,0});
    best.timed_out = timer.expired(cfg);
    return best;
}
}
