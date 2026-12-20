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
    expect_invalid([&]{ calculate_cost(t, cost, 1, 5); });
}
