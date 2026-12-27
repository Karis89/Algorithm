#include "genetic/genetic_solver.h"
#include "operators.h"

namespace jigsaw {
namespace {
using namespace genetic;

struct Individual {
    Layout layout;
    double cost;
};
using Population = std::vector<Individual>;

bool better(const Individual& a, const Individual& b) { return a.cost < b.cost; }

const Layout& tournament(const Population& pop, Rng& rng) {
    const int n = static_cast<int>(pop.size());
    int winner = pick(rng, n);
    for (int k = 1; k < 3; ++k) {
        int other = pick(rng, n);
        if (better(pop[other], pop[winner])) winner = other;
    }
    return pop[winner].layout;
}

Solution evolve(const CostMatrix& cost, const SolverConfig& cfg, bool region,
                const std::vector<Layout>& initial) {
    Timer timer;
    const Layout ids = identity(cost, cfg);
    const int size = cfg.population_size;
    if (size < 2 || cfg.generations < 0 || !std::isfinite(cfg.time_limit) ||
        !(cfg.mutation_rate >= 0 && cfg.mutation_rate <= 1) ||
        initial.size() > static_cast<size_t>(size) || (!region && cfg.local_search))
        throw std::invalid_argument("Invalid genetic configuration or initial population");
    for (const auto& layout : initial) check_layout(layout, cost.size());

    Rng rng(cfg.seed);
    std::bernoulli_distribution mutate(cfg.mutation_rate);
    Solution result;
    auto evaluate_one = [&](Population& pop, Layout p) {
        // 完整计分同时核对排列合法性，不依赖增量缓存。
        const double value = calculate_cost(p, cost, cfg.rows, cfg.cols);
        pop.push_back({std::move(p), value});
    };
    const int elites = std::min(2, size - 1);
    auto record = [&](Population& pop, int generation) {
        // 部分代也记录实际样本数。下一代必定继承上一代的最优个体。
        const int keep = std::min(elites, static_cast<int>(pop.size()));
        std::partial_sort(pop.begin(), pop.begin() + keep, pop.end(), better);
        double sum = 0;
        for (const auto& individual : pop) sum += individual.cost;
        result.layout = pop.front().layout;
        result.history.push_back({generation, timer.ms(), sum / pop.size(), result.layout,
                                  static_cast<int>(pop.size())});
    };

    // 两种交叉共用同一个初始化过程，未注入布局时同种子给出相同第 0 代。
    Population pop;
    for (int i = 0; i < size; ++i) {
        if (i > 0 && timer.expired(cfg)) break;
        if (i < static_cast<int>(initial.size())) evaluate_one(pop, initial[i]);
        else {
            Layout p = ids;
            std::shuffle(p.begin(), p.end(), rng);
            evaluate_one(pop, std::move(p));
        }
    }
    record(pop, 0);
    Choices best;
    if (region && cfg.generations && !timer.expired(cfg)) {
        best = nearest(cost, [&] { return timer.expired(cfg); });
        if (best.empty()) {
            result.timed_out = true;
            return result;
        }
    }
    for (int g = 0; g < cfg.generations && !timer.expired(cfg); ++g) {
        Population next(pop.begin(), pop.begin() + elites);
        while (static_cast<int>(next.size()) < size && !timer.expired(cfg)) {
            const auto& a = tournament(pop, rng);
            const auto& b = tournament(pop, rng);
            Layout child;
            if (region) {
                child = region_child(a, b, cost, best, cfg, rng, timer);
                if (child.empty()) break; // 丢弃未完成的交叉
                if (cfg.local_search) improve(child, cost, best, cfg, timer);
            } else {
                child = order_child(a, b, rng);
                if (cost.size() > 1 && mutate(rng)) {
                    int i = pick(rng, cost.size()), j = pick(rng, cost.size() - 1);
                    std::swap(child[i], child[j >= i ? j + 1 : j]);
                }
            }
            evaluate_one(next, std::move(child));
        }
        if (static_cast<int>(next.size()) == elites) break;
        pop.swap(next);
        record(pop, g + 1);
    }
    result.timed_out = timer.expired(cfg);
    return result;
}
}

Solution solve_genetic(const CostMatrix& cost, const SolverConfig& cfg) {
    return evolve(cost, cfg, false, {});
}

Solution solve_improved_genetic(const CostMatrix& cost, const SolverConfig& cfg,
                                const std::vector<Layout>& initial) {
    return evolve(cost, cfg, true, initial);
}
}
