#include "genetic/genetic_solver.h"
#include "test_support.h"

using namespace jigsaw;
int main() {
    SolverConfig cfg;
    cfg.population_size = 8;
    cfg.generations = 4;
    const auto s = make_sample(2, 3, 17);
    const auto c = fixture_costs(s, "hard", 17);
    auto verify = [&](const Solution& result) {
        check_layout(result.layout, 6);
        CHECK(!result.history.empty());
        double previous = std::numeric_limits<double>::infinity();
        for (const auto& item : result.history) {
            const double score = calculate_cost(item.best, c, 2, 3);
            CHECK(score <= previous);
            previous = score;
        }
        CHECK(previous == calculate_cost(result.layout, c, 2, 3));
    };
    Algorithms tests;
    tests.try_one([&]{ verify(solve_genetic(c, cfg)); });
    tests.try_one([&]{
        verify(solve_improved_genetic(c, cfg));
        verify(solve_improved_genetic(c, cfg, {{0, 1, 2, 3, 4, 5}}));
    });
    return tests.status();
}
