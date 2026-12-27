#include "operators.h"

namespace jigsaw::rotation {
namespace {
struct Member { OrientedLayout layout; double value; };
using Population = std::vector<Member>;

const OrientedLayout& tournament(const Population& pop, Rng& rng) {
    int n = static_cast<int>(pop.size());
    int winner = pick(rng,n);
    for (int k = 1; k < 3; ++k) {
        int other = pick(rng,n);
        if (pop[other].value < pop[winner].value) winner = other;
    }
    return pop[winner].layout;
}
}

Result genetic(const EdgeMatrix& cost, const SolverConfig& cfg, Init init) {
    Timer timer;
    validate(cost,cfg);
    const int n = cost.size(), size = cfg.population_size;
    if (size < 2 || cfg.generations < 0 || !(cfg.mutation_rate >= 0 && cfg.mutation_rate <= 1))
        throw std::invalid_argument("Invalid rotation GA parameters");
    Rng rng(cfg.seed);
    std::bernoulli_distribution mutation(cfg.mutation_rate);
    Result result;
    const int elites = std::min(2,size-1);
    auto add = [&](Population& pop, OrientedLayout p) {
        double value = score(p,cost,cfg);
        pop.push_back({std::move(p),value});
    };
    auto record = [&](Population& pop, int generation) {
        int count = static_cast<int>(pop.size());
        std::partial_sort(pop.begin(),pop.begin()+std::min(count,elites),pop.end(),
                          [](const Member& a,const Member& b) { return a.value < b.value; });
        double sum = 0;
        for (const auto& m : pop) sum += m.value;
        result.history.push_back({generation,timer.ms(),pop.front().value,sum/count,
                                  pop.front().layout,count});
    };

    Population pop;
    if (init != Init::Random) {
        auto budget = cfg;
        // mixed 的图合并与贪心共用搜索计时。保留旧的纯贪心种子用于消融实验。
        if (init == Init::Mixed) {
            budget.time_limit = std::max(1e-12,cfg.time_limit*0.4);
            add(pop,graph(cost,budget).layout);
        }
        budget.time_limit = cfg.time_limit * (init == Init::Mixed ? 0.5 : 0.25);
        std::vector<int> starts(4*n);
        std::iota(starts.begin(),starts.end(),0);
        std::shuffle(starts.begin(),starts.end(),rng);
        const int seeds = std::min({4*n,std::max(1,size/5),size-static_cast<int>(pop.size())});
        for (int k = 0; k < seeds && !timer.expired(budget); ++k) {
            auto p = fill(cost,budget,{starts[k]/4,starts[k]%4},timer);
            if (p.empty()) break;
            add(pop,std::move(p));
        }
    }
    while (static_cast<int>(pop.size()) < size && (pop.empty() || !timer.expired(cfg))) {
        OrientedLayout p;
        for (int i = 0; i < n; ++i) p.push_back({i,pick(rng,4)});
        std::shuffle(p.begin(),p.end(),rng);
        add(pop,std::move(p));
    }
    record(pop,0);
    for (int g = 0; g < cfg.generations && !timer.expired(cfg); ++g) {
        Population next(pop.begin(),pop.begin()+elites);
        while (static_cast<int>(next.size()) < size && !timer.expired(cfg)) {
            const auto& a = tournament(pop,rng);
            const auto& b = tournament(pop,rng);
            auto child = crossover(a,b,cost,cfg,rng,timer);
            if (child.empty()) break;
            if (mutation(rng)) mutate(child,cost,cfg,rng);
            if (cfg.local_search) improve(child,cost,cfg,timer);
            add(next,std::move(child));
        }
        if (static_cast<int>(next.size()) == elites) break;
        pop.swap(next);
        record(pop,g+1);
    }
    result.layout = result.history.back().best;
    result.timed_out = timer.expired(cfg);
    return result;
}
}
