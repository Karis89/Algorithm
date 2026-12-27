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
        CHECK(multi.layout == s.truth);
        for (int rows : {1, 2, 6}) {
            SolverConfig line;
            line.rows = rows;
            line.cols = 6 / rows;
            const auto sample = make_sample(line.rows, line.cols, 21);
            const auto costs = fixture_costs(sample, "easy", 21);
            CHECK(solve_multi_greedy(costs, line).layout == sample.truth);
            CHECK(solve_exhaustive(costs, line).layout == sample.truth);
        }
        SolverConfig single;
        single.rows = single.cols = 1;
        for (auto solve : {solve_exhaustive, solve_greedy, solve_multi_greedy}) {
            CHECK(solve(CostMatrix(1), single).layout == Layout{0});
            expect_invalid([&]{ solve(c, single); });
            check_layout(solve(fixture_costs(s, "flat", 1), cfg).layout, 6);
        }
        single.cols = 10;
        expect_invalid([&]{ solve_exhaustive(CostMatrix(10), single); });
    });
    return tests.status();
}
