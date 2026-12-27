#pragma once

#include "core/solver.h"

namespace jigsaw::rotation {
// rotation 为从输入碎片出发顺时针旋转的次数，每次 90 度。
struct Placement {
    int id = -1;
    int rotation = 0;
    bool operator==(Placement other) const {
        return id == other.id && rotation == other.rotation;
    }
};
using OrientedLayout = std::vector<Placement>;

struct OrientedSample {
    Puzzle puzzle;
    OrientedLayout truth;
};

void check(const OrientedLayout& p, int n);
OrientedSample scramble(Sample sample, std::uint32_t seed);
void render(const std::filesystem::path& path, const Puzzle& puzzle, const OrientedLayout& p);
OrientedLayout turn(OrientedLayout p, int rows, int cols, int quarter_turns);

// 这里的边序与固定方向版的 Direction 不同。物理边跟随输入碎片旋转。
enum Side { North, East, South, West };
inline int face(Placement tile, int direction) {
    return 4 * tile.id + ((direction + 4 - tile.rotation) % 4);
}
inline Placement facing(int physical, int direction) {
    return {physical / 4, (direction + 4 - physical % 4) % 4};
}
inline int adjacent(int i, int d, int rows, int cols) {
    switch (d) {
        case North: return i >= cols ? i - cols : -1;
        case East: return i % cols + 1 < cols ? i + 1 : -1;
        case South: return i + cols < rows * cols ? i + cols : -1;
        default: return i % cols ? i - 1 : -1;
    }
}

// 每条物理边对应的另一条边。外边界记为 -1。
std::vector<int> contacts(const OrientedLayout& p, int rows, int cols);
struct Scores {
    double position, orientation, complete, neighbor;
    int alignment; // 将原始解顺时针转多少个 90 度后，与参考图比较
};
Scores evaluate(const OrientedLayout& p, const OrientedLayout& truth, int rows, int cols);
}
