#include "rotation/oriented_puzzle.h"
#include <random>

namespace jigsaw::rotation {
namespace {
void rotate_pixels(Piece& tile, int turns) {
    const int s = tile.size;
    if (s < 2 || s > 16384 || tile.pixels.size() != static_cast<size_t>(s*s))
        throw std::invalid_argument("Invalid rotation tile");
    if (!turns) return;
    const auto src = tile.pixels;
    for (int y = 0; y < s; ++y) for (int x = 0; x < s; ++x) {
        int dest = turns == 1 ? x*s + s-1-y :
                   turns == 2 ? (s-1-y)*s + s-1-x : (s-1-x)*s + y;
        tile.pixels[dest] = src[y*s+x];
    }
}
}

void check(const OrientedLayout& p, int n) {
    if (n < 1 || p.size() != static_cast<size_t>(n))
        throw std::invalid_argument("Oriented layout size mismatch");
    std::vector<bool> used(n);
    for (auto t : p) {
        if (t.id < 0 || t.id >= n || used[t.id] || t.rotation < 0 || t.rotation > 3)
            throw std::invalid_argument("Bad tile id, duplicate or invalid rotation");
        used[t.id] = true;
    }
}

OrientedSample scramble(Sample sample, std::uint32_t seed) {
    const int n = checked_count(sample.puzzle.rows, sample.puzzle.cols);
    check_layout(sample.truth, n);
    std::mt19937 rng(seed);
    OrientedLayout truth(n);
    for (int i = 0; i < n; ++i) {
        int id = sample.truth[i];
        int r = std::uniform_int_distribution<int>(0, 3)(rng);
        rotate_pixels(sample.puzzle.pieces.at(id), r);
        truth[i] = {id, (4 - r) % 4};
    }
    return {std::move(sample.puzzle), std::move(truth)};
}

void render(const std::filesystem::path& path, const Puzzle& puzzle, const OrientedLayout& p) {
    check(p, checked_count(puzzle.rows, puzzle.cols));
    Puzzle copy = puzzle;
    Layout ids;
    for (auto t : p) {
        rotate_pixels(copy.pieces.at(t.id), t.rotation);
        ids.push_back(t.id);
    }
    write_ppm(path, copy, ids);
}

OrientedLayout turn(OrientedLayout p, int rows, int cols, int quarter_turns) {
    check(p, checked_count(rows, cols));
    if (quarter_turns < 0 || quarter_turns > 3) throw std::invalid_argument("Invalid turns");
    OrientedLayout next(p.size());
    for (int k = 0; k < quarter_turns; ++k) {
        for (int i = 0; i < rows * cols; ++i) {
            auto tile = p[i];
            tile.rotation = (tile.rotation + 1) % 4;
            next[(i % cols) * rows + rows - 1 - i / cols] = tile;
        }
        p.swap(next);
        std::swap(rows, cols);
    }
    return p;
}

std::vector<int> contacts(const OrientedLayout& p, int rows, int cols) {
    check(p, checked_count(rows, cols));
    std::vector<int> links(4 * p.size(), -1);
    for (int i = 0; i < rows * cols; ++i) for (int d : {East, South}) {
        int j = adjacent(i, d, rows, cols);
        if (j < 0) continue;
        int a = face(p[i], d), b = face(p[j], d ^ 2);
        links[a] = b;
        links[b] = a;
    }
    return links;
}
}
