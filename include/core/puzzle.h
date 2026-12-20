#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace jigsaw {
struct Pixel {
    std::uint8_t r, g, b;
};

struct Piece {
    int id;
    int size;
    std::vector<Pixel> pixels; // 行优先，索引 y * size + x
};

struct Puzzle {
    int rows, cols, piece_size;
    std::vector<Piece> pieces; // pieces[id].id == id，打乱后重新编号
};

using Layout = std::vector<int>; // 位置 -> 乱序编号

// 仅数据准备和独立评分持有 Sample，禁止把整个 Sample 传给算法。
struct Sample {
    Puzzle puzzle;
    Layout truth;
};

int checked_count(int rows, int cols);
void check_layout(const Layout& layout, int n);
Sample load_ppm(const std::filesystem::path& path, int rows, int cols, std::uint32_t seed);
Sample make_sample(int rows, int cols, std::uint32_t seed);
void write_ppm(const std::filesystem::path& path, const Puzzle& puzzle, const Layout& layout);
} // namespace jigsaw
