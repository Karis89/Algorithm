#include "test_support.h"
#include "../src/rotation/operators.h"

using namespace jigsaw;
using namespace jigsaw::rotation;

namespace {
void test_edges() {
    SolverConfig cfg;
    const auto original = load_ppm("data/samples/six.ppm",2,3,17);
    for (int seed = 0; seed < 20; ++seed) {
        const auto sample = scramble(original,seed);
        const auto& puzzle = sample.puzzle;
        const auto& p = sample.truth;
        const EdgeMatrix cost(puzzle,0.5);
        CHECK(score(p,EdgeMatrix(puzzle,0),cfg) == 13650);
        CHECK(score(p,cost,cfg) == 6825);
        CHECK(score(p,EdgeMatrix(puzzle,1),cfg) == 0);
        for (int a = 0; a < 24; ++a) {
            for (int d = 0; d < 4; ++d) CHECK(face(facing(a,d),d) == a);
            for (int b = 0; b < 24; ++b) {
                CHECK(cost(a,b) == cost(b,a));
                CHECK(std::isinf(cost(a,b)) == (a/4 == b/4));
                CHECK(cost(a,cost.nearest(a)) <= cost(a,b));
            }
        }
        expect_invalid([&]{ cost(3,-1); });
        expect_invalid([&]{ cost(24,0); });
    }
    CHECK(face({1,1},East) == 4);
    expect_invalid([&]{ EdgeMatrix bad(original.puzzle,1.1); });
    expect_invalid([]{ check({{0,1},{0,3}},2); });
    expect_invalid([]{ check({{0,4}},1); });
    expect_invalid([]{ turn({{0,0}},1,1,-1); });
}

void test_grid(int h, int w) {
    const int n = h*w;
    SolverConfig cfg;
    cfg.rows = h;
    cfg.cols = w;
    cfg.population_size = 9;
    cfg.generations = 5;
    cfg.mutation_rate = 1;
    cfg.local_search = true;
    const auto sample = scramble(make_sample(h,w,17),29);
    const auto& p = sample.truth;
    const EdgeMatrix cost(sample.puzzle,0.5);
    const auto initial = score(p,cost,cfg);
    Rng rng(42);
    for (int r = 0; r < 4; ++r) {
        const auto q = turn(p,h,w,r);
        auto rotated = cfg;
        if (r%2) std::swap(rotated.rows,rotated.cols);
        CHECK(contacts(p,h,w) == contacts(q,rotated.rows,rotated.cols));
        CHECK(score(q,cost,rotated) == initial);
        if (h != w && r%2) continue;
        const auto m = evaluate(q,p,h,w);
        CHECK(m.position == 1 && m.orientation == 1 && m.complete == 1 && m.neighbor == 1);
        CHECK(m.alignment == (4-r)%4);
        CHECK(crossover(p,q,cost,cfg,rng,Timer{}) == p);
    }
    if (n > 2) {
        auto wrong = p;
        wrong[0].rotation = (wrong[0].rotation+1)%4;
        auto m = evaluate(wrong,p,h,w);
        const int seams = 2*n-h-w, lost = (h>1)+(w>1);
        CHECK(m.position == 1 && m.orientation == double(n-1)/n && m.complete == m.orientation);
        CHECK(m.neighbor == double(seams-lost)/seams);
        wrong = p;
        std::swap(wrong[0],wrong[1]);
        m = evaluate(wrong,p,h,w);
        CHECK(m.position == double(n-2)/n && m.orientation == 1 && m.complete == m.position);
    }

    // 单块转动及相邻、非相邻交换都与全量重算对照。
    for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
        for (int r = 0; r < 4; ++r) for (int s = 0; s < 4; ++s) {
            auto q = p;
            q[j] = {p[i].id,s};
            q[i] = {p[j].id,r};
            CHECK(delta(p,i,q[i],j,q[j],cost,cfg) == score(q,cost,cfg)-initial);
        }
    }
    auto child = p;
    for (int k = 0; k < 30; ++k) {
        mutate(child,cost,cfg,rng);
        const double before = score(child,cost,cfg);
        improve(child,cost,cfg,Timer{});
        CHECK(score(child,cost,cfg) <= before);
    }
    for (bool mixed : {false,true}) {
        check(greedy(cost,cfg,mixed).layout,n);
        const auto result = genetic(cost,cfg,mixed);
        CHECK(!result.timed_out && result.history.size() == 6);
        CHECK(result.layout == genetic(cost,cfg,mixed).layout);
        CHECK(result.layout == result.history.back().best);
        double prev = std::numeric_limits<double>::infinity();
        for (const auto& frame : result.history) {
            CHECK(frame.best_cost == score(frame.best,cost,cfg));
            CHECK(frame.evaluated == cfg.population_size && frame.best_cost <= prev);
            prev = frame.best_cost;
        }
    }
    cfg.time_limit = 1e-12;
    const auto interrupted = genetic(cost,cfg,true);
    CHECK(interrupted.timed_out && !interrupted.history.empty());
    check(interrupted.layout,n);
    check(greedy(cost,cfg,true).layout,n);
}
}

int main() {
    test_edges();
    test_grid(1,1);
    test_grid(1,5);
    test_grid(5,1);
    test_grid(2,3);
    test_grid(3,3);
    test_grid(4,3);
}
