#include "test_support.h"

using namespace jigsaw;
int main() {
    expect_invalid([]{ checked_count(-1, 2); });
    expect_invalid([]{ checked_count(4097, 1); });
    expect_invalid([]{ check_layout({0, 0}, 2); });
    expect_invalid([]{ check_layout({1, 2}, 2); });
    expect_invalid([]{ CostMatrix(2).validate(); });
    auto sample = make_sample(2, 3, 17);
    CHECK(sample.truth == make_sample(2, 3, 17).truth);
    CHECK(make_sample(1, 1, 0).truth == Layout{0});
    for (int seed = 0; seed < 12; ++seed)
        CHECK(make_sample(1, 2, seed).truth.front() == 1);
    const auto& t = sample.truth;
    for (auto level : {"easy", "normal", "hard", "flat"}) {
        auto c = fixture_costs(sample, level, 17);
        c.validate();
        CHECK(std::isinf(c.right(1,1)));
        CHECK(c.left(1,2) == c.right(2,1));
        CHECK(c.up(1,2) == c.down(2,1));
    }
    const auto cost = fixture_costs(sample, "easy", 17);
    CHECK(cost.right(t[0], t[1]) == 1);
    CHECK(cost.right(t[2], t[3]) == 100);
    CHECK(cost.down(t[0], t[3]) == 1);
    CHECK(calculate_cost(t, cost, 2, 3) == 7);
    const auto image = load_ppm("data/samples/six.ppm", 2, 3, 17);
    CHECK(image.puzzle.piece_size == 2);
    CHECK(image.puzzle.pieces[image.truth[0]].pixels.front().r == 20);
    CHECK(image.puzzle.pieces[image.truth[5]].pixels.back().b == 145);
    // 原图亮度是 20+10*x+25*y。逐个像素核查局部坐标，旋转或翻转都会失败。
    for (int seed : {0, 17, 101}) {
        const auto sample = load_ppm("data/samples/six.ppm", 2, 3, seed);
        check_layout(sample.truth, 6);
        for (int pos = 0; pos < 6; ++pos) {
            const auto& tile = sample.puzzle.pieces[sample.truth[pos]];
            CHECK(tile.id == sample.truth[pos] && tile.size == 2 && tile.pixels.size() == 4);
            for (int y = 0; y < 2; ++y) {
                for (int x = 0; x < 2; ++x) {
                    const int value = 20 + 10 * (pos % 3 * 2 + x) + 25 * (pos / 3 * 2 + y);
                    const auto p = tile.pixels[y * 2 + x];
                    CHECK(p.r == value && p.g == value && p.b == value);
                }
            }
        }
    }
    // 6×4 像素虽然能分成 2 行 2 列，但那样每块是 3×2，必须拒绝。
    bool rejected = false;
    try { load_ppm("data/samples/six.ppm", 2, 2, 17); }
    catch (const std::runtime_error&) { rejected = true; }
    CHECK(rejected);
    expect_invalid([&]{ calculate_cost(t, cost, 1, 5); });
}
