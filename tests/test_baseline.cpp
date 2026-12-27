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
        CHECK(solve_greedy_from(c, cfg, s.truth.front()).layout == s.truth);
        expect_invalid([&]{ solve_greedy_from(c, cfg, 6); });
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
    tests.try_one([&]{
        SolverConfig grid;
        grid.rows = grid.cols = 20;
        grid.time_limit = 30;
        auto sample = make_sample(20, 20, 17);
        auto costs = fixture_costs(sample, "easy", 17);
        expect_invalid([&]{ solve_exhaustive(costs, grid); });
        auto graph = solve_graph(costs, grid);
        CHECK(!graph.timed_out);
        check_layout(graph.layout, 400);
        CHECK(graph.layout == sample.truth);
        CHECK(calculate_cost(graph.layout, costs, 20, 20) == 760);
        CHECK(!graph.merges.empty());
        for (const auto& m : graph.merges) {
            CHECK(m.a >= 0 && m.a < 400 && m.b >= 0 && m.b < 400 && m.a != m.b);
            CHECK(m.direction >= 0 && m.direction < 4);
        }
    });
    tests.try_one([&]{
        SolverConfig grid;
        grid.rows = 7;
        grid.cols = 9;
        auto sample = make_sample(7, 9, 101);
        auto costs = fixture_costs(sample, "easy", 8);
        // A single misleading edge is cheaper than the correct neighbor.
        costs.set_right(sample.truth[15], sample.truth[51], 0.8);
        CHECK(solve_graph(costs, grid).layout == sample.truth);
        CHECK(costs.right(sample.truth[15], sample.truth[51]) == 0.8);
        auto flat = fixture_costs(sample, "flat", 8);
        auto first = solve_graph(flat, grid);
        check_layout(first.layout, 63);
        CHECK(first.layout == solve_graph(flat, grid).layout);
    });
    return tests.status();
}
