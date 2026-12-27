#include "test_support.h"
#include "../src/rotation/operators.h"
#include "../src/rotation/assembly.h"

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
    check(greedy(cost,cfg,false).layout,n);
    check(greedy(cost,cfg,true).layout,n);
    std::vector<GraphStep> trace;
    const auto assembled = graph(cost,cfg,&trace);
    check(assembled.layout,n);
    int previous = 0;
    for (const auto& frame : trace) {
        CHECK(frame.merges > previous && frame.merges < n);
        previous = frame.merges;
        std::vector<bool> seen(n);
        for (auto t : frame.region) if (t.id != -1) {
            CHECK(t.id >= 0 && t.id < n && !seen[t.id]);
            CHECK(t.rotation >= 0 && t.rotation < 4);
            seen[t.id] = true;
        }
    }
    CHECK(n == 1 || !trace.empty());
    CHECK(!assembled.timed_out && assembled.layout == graph(cost,cfg).layout);
    for (auto init : {Init::Random,Init::GreedyMixed,Init::Mixed}) {
        const auto result = genetic(cost,cfg,init);
        if (init == Init::Mixed) CHECK(result.history.front().best_cost <= score(assembled.layout,cost,cfg));
        CHECK(!result.timed_out && result.history.size() == 6);
        CHECK(result.layout == genetic(cost,cfg,init).layout);
        CHECK(result.layout == result.history.back().best);
        double prev = std::numeric_limits<double>::infinity();
        for (const auto& frame : result.history) {
            CHECK(frame.best_cost == score(frame.best,cost,cfg));
            CHECK(frame.evaluated == cfg.population_size && frame.best_cost <= prev);
            prev = frame.best_cost;
        }
    }
    cfg.time_limit = 1e-12;
    const auto stopped = graph(cost,cfg);
    check(stopped.layout,n);
    // 单块可能在计时器跳动前完成。非平凡的超时场景另用大图覆盖。
    const auto interrupted = genetic(cost,cfg,Init::Mixed);
    CHECK(interrupted.timed_out && !interrupted.history.empty());
    check(interrupted.layout,n);
    check(greedy(cost,cfg,true).layout,n);
}

void test_components() {
    assembly::Components parts(3,3);
    CHECK(parts.join(0*4+South,1*4+North));
    CHECK(parts.join(2*4+South,3*4+North));
    CHECK(parts.join(3*4+West,4*4+East));
    // (0,1) 和 (2,3,4) 两组按此接缝合并会让 1 与 4 重叠。
    CHECK(!parts.join(0*4+East,2*4+West));
    CHECK(parts.largest().tiles.size() == 3);
    CHECK(parts.join(0*4+West,2*4+East));
    CHECK(parts.largest().tiles.size() == 5);
    CHECK(!parts.join(0*4+South,1*4+North));

    assembly::Components line(1,4);
    CHECK(line.join(South,4+North));
    CHECK(!line.join(East,8+West));
    CHECK(line.join(8+East,12+West));
    CHECK(line.join(4+South,8+West));
    const auto& g = line.largest();
    CHECK(g.width == 1 && g.height == 4);
    CHECK(g.tiles[2].piece.rotation == 1 && g.tiles[3].piece.rotation == 1);
    CHECK(g.tiles[2].y == 2 && g.tiles[3].y == 3);
}

void test_unique_seams(int h, int w) {
    // 构造各条接缝颜色唯一、外边界也互不相同的像素图。
    auto source = make_sample(h,w,17);
    const int s = source.puzzle.piece_size;
    for (int i = 0; i < h*w; ++i) {
        auto& pixels = source.puzzle.pieces[source.truth[i]].pixels;
        std::fill(pixels.begin(),pixels.end(),Pixel{});
        for (int d = 0; d < 4; ++d) {
            int j = adjacent(i,d,h,w);
            int label = 1 + (j < 0 || i < j ? 4*i+d : 4*j+(d^2));
            for (int k = 1; k < s-1; ++k) {
                int index[] = {k,k*s+s-1,s*(s-1)+k,k*s};
                pixels[index[d]] = {static_cast<std::uint8_t>(label),0,0};
            }
        }
    }
    SolverConfig cfg;
    cfg.rows = h;
    cfg.cols = w;
    for (int seed : {0,17,29,33}) {
        const auto input = scramble(source,seed);
        const EdgeMatrix cost(input.puzzle,0);
        auto solution = graph(cost,cfg);
        CHECK(!solution.timed_out && score(solution.layout,cost,cfg) == 0);
        CHECK(evaluate(solution.layout,input.truth,h,w).complete == 1);
        if (h < 2 || w < 2) continue;
        const auto links = assembly::refine(cost,cfg,Timer{});
        const auto truth = contacts(input.truth,h,w);
        int verified = 0;
        for (auto e : links) if (truth[e.a] == e.b) {
            CHECK(e.support > 0.5);
            ++verified;
        }
        CHECK(verified == 2*h*w-h-w);
        // 从已知角块出发，直接检查生长路径，不依赖基础装箱结果。
        assembly::Region corner{{{input.truth[0],0,0}},1,1};
        auto grown = assembly::grow(corner,links,cost,cfg,Timer{});
        CHECK(grown == input.truth);
        auto shifted = grown;
        for (int i = 0; i < h*w; ++i)
            shifted[i] = grown[((i/w+1)%h)*w+(i%w+1)%w];
        assembly::align(shifted,cost,cfg);
        CHECK(shifted == grown);
    }
}

void test_graph_limits() {
    auto source = make_sample(10,10,31);
    for (auto& tile : source.puzzle.pieces)
        std::fill(tile.pixels.begin(),tile.pixels.end(),Pixel{});
    const EdgeMatrix cost(source.puzzle,0.5);
    SolverConfig cfg;
    expect_invalid([&]{ graph(cost,cfg); });
    cfg.rows = cfg.cols = 10;
    const auto flat = graph(cost,cfg);
    CHECK(!flat.timed_out && score(flat.layout,cost,cfg) == 0);
    cfg.time_limit = 1e-12;
    const auto interrupted = graph(cost,cfg);
    CHECK(interrupted.timed_out);
    check(interrupted.layout,100);
}
}

int main() {
    test_components();
    test_unique_seams(2,2);
    test_unique_seams(3,5);
    test_unique_seams(5,3);
    test_unique_seams(1,6);
    test_graph_limits();
    test_edges();
    test_grid(1,1);
    test_grid(1,5);
    test_grid(5,1);
    test_grid(2,3);
    test_grid(3,3);
    test_grid(4,3);
}
