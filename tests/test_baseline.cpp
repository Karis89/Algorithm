#include "baseline/baseline.h"
#include "test_support.h"

using namespace jigsaw;
int main() {
    const auto s = make_sample(2, 3, 17);
    const auto c = fixture_costs(s, "easy", 17);
    SolverConfig cfg;
    Algorithms tests;
    tests.try_one([&]{
        auto best = solve_exhaustive(c, cfg);
        CHECK(best.layout == s.truth);
        CHECK(calculate_cost(best.layout, c, 2, 3) == 7);
    });
    tests.try_one([&]{
        auto greedy = solve_greedy(c, cfg);
        check_layout(greedy.layout, 6);
        CHECK(greedy.layout.front() == 0);
    });
    tests.try_one([&]{
        auto multi = solve_multi_greedy(c, cfg);
        check_layout(multi.layout, 6);
    });
    return tests.status();
}
