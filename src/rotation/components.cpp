#include "assembly.h"

namespace jigsaw::rotation::assembly {
namespace {
const Tile& find_tile(const Region& group, int id) {
    for (const auto& tile : group.tiles) if (tile.piece.id == id) return tile;
    throw std::logic_error("Missing tile in rotation component");
}
}

Region Region::turned(int turns) const {
    Region out = *this;
    for (int k = 0; k < turns; ++k) {
        for (auto& t : out.tiles) {
            const int x = t.x;
            t.x = out.height - 1 - t.y;
            t.y = x;
            t.piece.rotation = (t.piece.rotation + 1) % 4;
        }
        std::swap(out.width,out.height);
    }
    return out;
}

Components::Components(int rows, int cols)
    : rows_(rows), cols_(cols), owner_(checked_count(rows,cols)),
      groups_(owner_.size()), occupied_(owner_.size()) {
    for (int i = 0; i < rows*cols; ++i) {
        owner_[i] = i;
        groups_[i] = {{{{i,0},0,0}},1,1};
    }
}

bool Components::join(int a, int b) {
    int first = owner_.at(a/4), second = owner_.at(b/4);
    if (first == second) return false;
    if (groups_[first].tiles.size() < groups_[second].tiles.size()) {
        std::swap(first,second);
        std::swap(a,b);
    }
    auto& fixed = groups_[first];
    const auto& moving = groups_[second];
    const auto& anchor = find_tile(fixed,a/4);
    // 使 b 所在的整块区域一起转动，直到两条接缝的外法线相反。
    const int d = (a%4 + anchor.piece.rotation) % 4;
    const int target = facing(b,d^2).rotation;
    const int turns = (target + 4 - find_tile(moving,b/4).piece.rotation) % 4;
    auto next = moving.turned(turns);
    const auto& other = find_tile(next,b/4);
    constexpr int step_x[] = {0,1,0,-1}, step_y[] = {-1,0,1,0};
    const int tx = anchor.x + step_x[d] - other.x;
    const int ty = anchor.y + step_y[d] - other.y;
    const int left = std::min(0,tx), top = std::min(0,ty);
    const int w = std::max(fixed.width,tx+next.width)-left;
    const int h = std::max(fixed.height,ty+next.height)-top;
    // 长方形允许整组稍后再转 90° 装入，碰撞检查使用局部宽度。
    if ((w > cols_ || h > rows_) && (h > cols_ || w > rows_)) return false;
    std::fill(occupied_.begin(),occupied_.end(),false);
    for (const auto& t : fixed.tiles) occupied_[(t.y-top)*w+t.x-left] = true;
    for (auto& t : next.tiles) {
        t.x += tx-left;
        t.y += ty-top;
        if (occupied_[t.y*w+t.x]) return false;
    }
    // 所有约束通过后才更新坐标和所有权。
    for (auto& t : fixed.tiles) { t.x -= left; t.y -= top; }
    for (const auto& t : next.tiles) {
        owner_[t.piece.id] = first;
        fixed.tiles.push_back(t);
    }
    fixed.width = w;
    fixed.height = h;
    groups_[second] = {};
    return true;
}

const Region& Components::largest() const {
    return *std::max_element(groups_.begin(),groups_.end(),[](const Region& a,const Region& b) {
        return a.tiles.size() < b.tiles.size();
    });
}

OrientedLayout Components::pack(const EdgeMatrix& cost, const SolverConfig& cfg,
                                const Timer& timer) const {
    std::vector<const Region*> order;
    for (const auto& group : groups_) if (group.tiles.size() > 1) order.push_back(&group);
    std::stable_sort(order.begin(),order.end(),[](const Region* a,const Region* b) {
        return a->tiles.size() > b->tiles.size();
    });
    OrientedLayout p(cost.size());
    std::vector<bool> used(cost.size());
    auto seams = [&](int i, Placement t, int& count) {
        double value = 0;
        for (int d = 0; d < 4; ++d) {
            const int j = adjacent(i,d,rows_,cols_);
            if (j >= 0 && p[j].id >= 0) {
                value += cost.between(t,p[j],d);
                ++count;
            }
        }
        return value;
    };
    for (const auto* group : order) {
        double low = std::numeric_limits<double>::infinity();
        int offset = -1, angle = 0;
        for (int r = 0; r < 4; ++r) {
            auto g = group->turned(r);
            for (int y = 0; y <= rows_-g.height; ++y) {
                if (timer.expired(cfg)) return {};
                for (int x = 0; x <= cols_-g.width; ++x) {
                    int count = 0;
                    double value = 0;
                    bool fits = true;
                    for (const auto& t : g.tiles) {
                        int i = (y+t.y)*cols_ + x+t.x;
                        if (p[i].id >= 0) { fits = false; break; }
                        value += seams(i,t.piece,count);
                    }
                    if (!fits) continue;
                    value = count ? value/count : std::numeric_limits<double>::infinity();
                    if (offset < 0 || value < low) {
                        offset = y*cols_+x;
                        angle = r;
                        low = value;
                    }
                }
            }
        }
        // 放不下的区域拆回单片，与所有未用碎片一起补空。
        if (offset < 0) continue;
        const auto placed = group->turned(angle);
        for (const auto& t : placed.tiles) {
            p[offset+t.y*cols_+t.x] = t.piece;
            used[t.piece.id] = true;
        }
    }
    for (int i = 0; i < cost.size(); ++i) if (p[i].id < 0) {
        if (timer.expired(cfg)) return {};
        double low = std::numeric_limits<double>::infinity();
        for (int id = 0; id < cost.size(); ++id) if (!used[id]) {
            for (int r = 0; r < 4; ++r) {
                int count = 0;
                double value = seams(i,{id,r},count);
                if (value < low) { low = value; p[i] = {id,r}; }
            }
        }
        used[p[i].id] = true;
    }
    return p;
}
}
