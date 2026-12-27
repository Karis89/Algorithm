#include "core/puzzle.h"
#include <algorithm>
#include <fstream>
#include <random>
#include <stdexcept>
#include <string>

namespace jigsaw {
int checked_count(int rows, int cols) {
    // 两张 double 矩阵的防误分配上限，放宽前请先估算内存。
    if (rows < 1 || cols < 1 || rows > 4096 / cols)
        throw std::invalid_argument("Grid requires 1..4096 pieces");
    return rows * cols;
}

void check_layout(const Layout& layout, int n) {
    if (n <= 0 || layout.size() != static_cast<std::size_t>(n))
        throw std::invalid_argument("Layout size mismatch");
    std::vector<bool> used(n);
    for (int id : layout) {
        if (id < 0 || id >= n || used[id])
            throw std::invalid_argument("Repeated or invalid tile id");
        used[id] = true;
    }
}

namespace {
Sample split(const std::vector<Pixel>& image, int rows, int cols, int side, std::uint32_t seed) {
    const int n = checked_count(rows, cols);
    Layout truth(n);
    for (int i = 0; i < n; ++i) truth[i] = i;
    // Fisher-Yates 只打乱编号。truth[原图位置] = 乱序编号，留给独立评分器。
    std::mt19937 rng(seed);
    do {
        for (int i = n - 1; i > 0; --i) {
            const int j = std::uniform_int_distribution<int>(0, i)(rng);
            std::swap(truth[i], truth[j]);
        }
    } while (n > 1 && std::is_sorted(truth.begin(), truth.end())); // 整体未变就重抽
    Puzzle puzzle{rows, cols, side, std::vector<Piece>(n)};
    for (int pos = 0; pos < n; ++pos) {
        const int id = truth[pos];
        auto& tile = puzzle.pieces[id];
        tile.id = id;
        tile.size = side;
        tile.pixels.reserve(side * side);
        // 先找到方块的左上角。逐行原样复制，块内 (x,y) 不交换也不翻转。
        const int x0 = (pos % cols) * side;
        const int y0 = (pos / cols) * side;
        for (int y = 0; y < side; ++y) {
            const int offset = (y0 + y) * (cols * side) + x0;
            for (int x = 0; x < side; ++x) tile.pixels.push_back(image[offset + x]);
        }
    }
    return {std::move(puzzle), std::move(truth)};
}

int number(std::istream& in, int maximum) {
    std::string token;
    while (in >> token) {
        if (token[0] == '#') {
            std::getline(in, token);
            continue;
        }
        int value = 0;
        for (char ch : token) {
            if (ch < '0' || ch > '9') throw std::runtime_error("Invalid PPM number");
            value = value * 10 + ch - '0';
            if (value > maximum) throw std::runtime_error("PPM number out of range");
        }
        return value;
    }
    throw std::runtime_error("Truncated PPM");
}
} // namespace

Sample load_ppm(const std::filesystem::path& path, int rows, int cols, std::uint32_t seed) {
    checked_count(rows, cols);
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open image: " + path.string());
    std::string magic;
    input >> magic;
    if (magic != "P3" && magic != "P6") throw std::runtime_error("Expected P3/P6 PPM");
    const int width = number(input, 16384), height = number(input, 16384);
    if (width == 0 || height == 0 || width * height > 16777216 ||
        width % cols || height % rows || width / cols != height / rows || width / cols < 2)
        throw std::runtime_error("Expected square tiles of side >= 2 and <= 16 Mi pixels total");
    if (number(input, 65535) != 255) throw std::runtime_error("Expected maxval 255");
    if (magic == "P6") {
        const int sep = input.get();
        if (sep == '\r' && input.peek() == '\n') input.get();
        if (sep != '\r' && sep != '\n' && sep != ' ' && sep != '\t')
            throw std::runtime_error("Missing PPM raster separator");
    }
    auto channel = [&]() {
        const int v = magic == "P3" ? number(input, 255) : input.get();
        if (v < 0) throw std::runtime_error("Truncated P6 raster");
        return static_cast<std::uint8_t>(v);
    };
    std::vector<Pixel> image(width * height);
    for (auto& p : image) p = {channel(), channel(), channel()};
    return split(image, rows, cols, width / cols, seed);
}

Sample make_sample(int rows, int cols, std::uint32_t seed) {
    const int n = checked_count(rows, cols);
    constexpr int side = 16;
    std::vector<Pixel> pixels(n * side * side);
    for (int y = 0; y < rows * side; ++y) {
        for (int x = 0; x < cols * side; ++x) {
            const int u = 255 * x / (cols * side - 1);
            const int v = 255 * y / (rows * side - 1);
            pixels[y * cols * side + x] = {static_cast<std::uint8_t>(u),
                                           static_cast<std::uint8_t>(205 - v / 2),
                                           static_cast<std::uint8_t>(v)};
        }
    }
    return split(pixels, rows, cols, side, seed);
}

void write_ppm(const std::filesystem::path& path, const Puzzle& puzzle, const Layout& layout) {
    check_layout(layout, checked_count(puzzle.rows, puzzle.cols));
    const int side = puzzle.piece_size;
    std::ofstream out(path, std::ios::binary);
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out << "P6\n" << puzzle.cols * side << ' ' << puzzle.rows * side << "\n255\n";
    for (int row = 0; row < puzzle.rows; ++row)
        for (int y = 0; y < side; ++y)
            for (int col = 0; col < puzzle.cols; ++col) {
                const auto& tile = puzzle.pieces.at(layout[row * puzzle.cols + col]);
                for (int x = 0; x < side; ++x) {
                    const auto p = tile.pixels.at(y * side + x);
                    out.put(static_cast<char>(p.r)).put(static_cast<char>(p.g)).put(static_cast<char>(p.b));
                }
            }
    out.close();
}
} // namespace jigsaw
