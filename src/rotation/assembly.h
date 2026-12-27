#pragma once

#include "operators.h"

namespace jigsaw::rotation::assembly {
struct Tile {
    Placement piece;
    int x, y;
};
struct Region {
    std::vector<Tile> tiles;
    int width = 0, height = 0;
    Region turned(int turns) const;
};

// 每个区域独立使用局部坐标，左上角归一化到 (0,0)。
class Components {
public:
    Components(int rows, int cols);
    bool join(int edge_a, int edge_b);
    const Region& largest() const;
    OrientedLayout pack(const EdgeMatrix&, const SolverConfig&, const Timer&) const;
private:
    int rows_, cols_;
    std::vector<int> owner_;
    std::vector<Region> groups_;
    std::vector<bool> occupied_;
};

struct Link {
    int a, b;
    double weight, support;
};
std::vector<Link> refine(const EdgeMatrix&, const SolverConfig&, const Timer&);
OrientedLayout grow(const Region& seed, const std::vector<Link>&, const EdgeMatrix&,
                    const SolverConfig&, const Timer&);
void align(OrientedLayout&, const EdgeMatrix&, const SolverConfig&);
}
