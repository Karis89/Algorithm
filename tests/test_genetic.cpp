#include "genetic/genetic_solver.h"
#include "../src/genetic/operators.h"
#include "test_support.h"

using namespace jigsaw;
using namespace jigsaw::genetic;

namespace {
void verify(const Solution& result, const CostMatrix& c, const SolverConfig& cfg) {
    CHECK(!result.history.empty());
    CHECK(result.history.back().best == result.layout);
    if (!result.timed_out)
        CHECK(static_cast<int>(result.history.size()) == cfg.generations + 1);
    double previous = std::numeric_limits<double>::infinity(), elapsed = 0;
    int index = 0;
    for (const auto& item : result.history) {
        const double score = calculate_cost(item.best, c, cfg.rows, cfg.cols);
        CHECK(item.generation == index++);
        CHECK(item.evaluated > 0 && item.evaluated <= cfg.population_size);
        if (!result.timed_out) CHECK(item.evaluated == cfg.population_size);
        CHECK(score <= previous && score <= item.mean_cost + 1e-9);
        CHECK(item.elapsed_ms >= elapsed);
        previous = score;
        elapsed = item.elapsed_ms;
    }
}

void operators_on_grid(int rows, int cols) {
    SolverConfig cfg;
    cfg.rows = rows;
    cfg.cols = cols;
    cfg.time_limit = 30;
    const auto sample = make_sample(rows, cols, 19);
    const auto cost = fixture_costs(sample, "hard", 11);
    const auto best = nearest(cost);
    auto a = sample.truth, b = a;
    Rng rng(23);
    Timer timer;
    for (int rep = 0; rep < 20; ++rep) {
        std::shuffle(a.begin(), a.end(), rng);
        std::shuffle(b.begin(), b.end(), rng);
        cfg.mutation_rate = rep % 2;
        check_layout(order_child(a, b, rng), cost.size());
        check_layout(region_child(a, b, cost, best, cfg, rng, timer), cost.size());
        if (cfg.mutation_rate == 0) {
            // 一致父代应保留所有邻接关系，种子不必恰好在左上角。
            CHECK(region_child(a, a, cost, best, cfg, rng, timer) == a);
        }
        const auto before = calculate_cost(a, cost, rows, cols);
        for (int i = 0; i < cost.size(); ++i) for (int j = i; j < cost.size(); ++j) {
            double delta = swap_delta(a, i, j, cost, cfg);
            std::swap(a[i], a[j]);
            CHECK(before + delta == calculate_cost(a, cost, rows, cols));
            std::swap(a[i], a[j]);
        }
        improve(a, cost, best, cfg, timer);
        CHECK(calculate_cost(a, cost, rows, cols) <= before);
    }
}
}

int main() {
    operators_on_grid(1, 1);
    operators_on_grid(1, 8);
    operators_on_grid(8, 1);
    operators_on_grid(2, 3);
    operators_on_grid(5, 7);

    SolverConfig cfg;
    cfg.population_size = 8;
    cfg.generations = 4;
    const auto s = make_sample(2, 3, 17);
    const auto c = fixture_costs(s, "hard", 17);
    CHECK(nearest(c, []{ return true; }).empty());
    const auto ga = solve_genetic(c, cfg);
    const auto region = solve_improved_genetic(c, cfg);
    verify(ga, c, cfg);
    verify(region, c, cfg);
    CHECK(ga.history.front().best == region.history.front().best);
    CHECK(ga.history.front().mean_cost == region.history.front().mean_cost);
    CHECK(!ga.timed_out && !region.timed_out);

    cfg.local_search = true;
    const auto easy = fixture_costs(s, "easy", 17);
    auto broken = s.truth;
    std::swap(broken[1], broken[4]);
    improve(broken, easy, nearest(easy), cfg, Timer{});
    CHECK(broken == s.truth);
    const auto seeded = solve_improved_genetic(easy, cfg, {s.truth});
    verify(seeded, easy, cfg);
    CHECK(seeded.history.front().best == s.truth && seeded.layout == s.truth);
    expect_invalid([&]{ solve_improved_genetic(c, cfg, {{0,1,1,3,4,5}}); });
    expect_invalid([&]{ solve_improved_genetic(c, cfg, std::vector<Layout>(9, s.truth)); });
    expect_invalid([&]{ solve_genetic(c, cfg); });

    cfg.population_size = 2;
    cfg.mutation_rate = 1;
    const auto flat = fixture_costs(s, "flat", 17);
    verify(solve_improved_genetic(flat, cfg), flat, cfg);
    const auto x = solve_improved_genetic(c, cfg), y = solve_improved_genetic(c, cfg);
    verify(x, c, cfg);
    verify(y, c, cfg);
    CHECK(x.history.size() == y.history.size());
    for (size_t i = 0; i < x.history.size(); ++i) {
        CHECK(x.history[i].best == y.history[i].best);
        CHECK(x.history[i].mean_cost == y.history[i].mean_cost);
    }
    cfg.time_limit = 1e-12;
    auto stopped = solve_improved_genetic(easy, cfg, {s.truth});
    verify(stopped, easy, cfg);
    CHECK(stopped.timed_out && stopped.layout == s.truth);
    cfg.local_search = false;
    verify(solve_genetic(c, cfg), c, cfg);
    cfg.population_size = 1;
    expect_invalid([&]{ solve_genetic(c, cfg); });
}
