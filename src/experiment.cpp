#include "experiment.h"
#include "rotation/rotation_solver.h"
#include "baseline/baseline.h"
#include "evaluation/metrics.h"
#include "genetic/genetic_solver.h"
#include "matching/matcher.h"
#include "core/adjacency.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using namespace jigsaw;

namespace {
CostMatrix match(const Puzzle& puzzle, const std::string& name, double lambda) {
    if (name == "ssd") return compute_ssd(puzzle);
    if (name == "gradient") return compute_gradient(puzzle);
    if (name == "fusion") return compute_fusion(puzzle, lambda);
    throw std::invalid_argument("Unknown matcher: " + name);
}

// B 的初始化也消耗搜索预算。限定图合并和贪心的份额，为演化留出时间。
Solution mixed_region(const CostMatrix& cost, const SolverConfig& cfg) {
    Timer timer;
    SolverConfig budget = cfg;
    budget.time_limit = std::max(1e-12, cfg.time_limit * 0.4);
    const double init_limit_ms = 0.5 * cfg.time_limit * 1000;
    std::vector<Layout> initial;
    initial.push_back(solve_graph(cost, budget).layout);
    const int count = std::max(1, cfg.population_size / 5);
    std::mt19937 rng(cfg.seed);
    auto starts = identity(cost, cfg);
    std::shuffle(starts.begin(), starts.end(), rng);
    for (int i = 0; i < std::min(count, cost.size()); ++i) {
        budget.time_limit = (init_limit_ms - timer.ms()) / 1000;
        if (budget.time_limit <= 0) break;
        initial.push_back(solve_greedy_from(cost, budget, starts[i]).layout);
    }
    for (int i = 1; i < count && cost.size() > 1 && timer.ms() < init_limit_ms; ++i) {
        Layout p = initial.front();
        std::shuffle(starts.begin(), starts.end(), rng);
        for (int k = 0; k < std::min(i, cost.size() / 2); ++k)
            std::swap(p[starts[2*k]], p[starts[2*k+1]]);
        initial.push_back(std::move(p));
    }
    const double elapsed = timer.ms();
    budget.time_limit = std::max(1e-12, cfg.time_limit - elapsed / 1000);
    auto result = solve_improved_genetic(cost, budget, initial);
    for (auto& frame : result.history) frame.elapsed_ms += elapsed;
    result.timed_out = timer.expired(cfg);
    return result;
}

Solution solve(const CostMatrix& cost, const SolverConfig& c, const std::string& name,
               const std::string& init) {
    if (name == "exhaustive") {
        if (cost.size() > 9) throw std::invalid_argument("Exhaustive demo limited to 9 pieces");
        return solve_exhaustive(cost, c);
    }
    if (name == "graph") return solve_graph(cost, c);
    if (name == "greedy") return solve_greedy(cost, c);
    if (name == "multi-greedy") return solve_multi_greedy(cost, c);
    if (name == "ga") return solve_genetic(cost, c);
    if (name == "region-ga")
        return init == "mixed" ? mixed_region(cost, c) : solve_improved_genetic(cost, c);
    if (name != "demo") throw std::invalid_argument("Unknown solver: " + name);
    // 仅验证管线。绝不把真值当作求解结果。
    Solution demo;
    for (int i = 0; i < cost.size(); ++i) demo.layout.push_back(i);
    return demo;
}

std::ofstream csv(const fs::path& path) {
    std::ofstream stream(path);
    stream.exceptions(std::ios::failbit | std::ios::badbit);
    stream << std::setprecision(17);
    return stream;
}

std::string quote(const std::string& field) {
    std::string out = "\"";
    for (char ch : field) {
        if (ch == '"') out += '"';
        out += ch;
    }
    return out + '"';
}
void write_metrics(const Options& o, const std::string& mode, int side,
                   double prep_ms, double search_ms, double total, double pos,
                   double neighbor_acc, bool exact, bool timed_out,
                   const rotation::Scores* rot = nullptr) {
    const auto& c = o.config;
    const fs::path dir(o.output);
    // 最后写 metrics，以便批处理识别完成的任务。
    auto out = csv(dir / "metrics.csv");
    out << "mode,image,fixture,matcher,solver,rows,cols,piece_size,shuffle_seed,seed,lambda,"
           "population,generations,mutation,time_limit_s,prep_ms,search_ms,total_cost,"
           "position_acc,neighbor_acc,exact,timed_out,init,local_search";
    if (rot) out << ",rotation_seed,orientation_acc,complete_acc,alignment_deg";
    out << '\n';
    out << mode << ',' << quote(o.image) << ',' << o.fixture << ',' << o.matcher << ','
        << o.solver << ',' << c.rows << ',' << c.cols << ',' << side << ','
        << o.shuffle_seed << ',' << c.seed << ',' << o.lambda << ',' << c.population_size << ','
        << c.generations << ',' << c.mutation_rate << ',' << c.time_limit << ',' << prep_ms << ','
        << search_ms << ',' << total << ',' << pos << ',' << neighbor_acc
        << ',' << exact << ',' << timed_out << ','
        << (o.solver == "ga" || o.solver == "region-ga" ? o.init : "none") << ','
        << c.local_search;
    if (rot) out << ',' << o.rotation_seed << ',' << rot->orientation << ',' << rot->complete
                 << ',' << rot->alignment * 90;
    out << '\n';
    out.close();
}

void run_rotated(const Options& o) {
    const auto& c = o.config;
    const fs::path dir(o.output);
    auto sample = rotation::scramble(load_ppm(o.image,c.rows,c.cols,o.shuffle_seed),o.rotation_seed);
    const auto start = Clock::now();
    const rotation::EdgeMatrix cost(sample.puzzle,o.lambda);
    const auto ready = Clock::now();
    const auto init = o.init == "mixed" ? rotation::Init::Mixed :
                      o.init == "greedy-mixed" ? rotation::Init::GreedyMixed : rotation::Init::Random;
    std::vector<rotation::GraphStep> merges;
    const auto result = o.solver == "region-ga" ? rotation::genetic(cost,c,init) :
                        o.solver == "graph" ? rotation::graph(cost,c,&merges) :
                        rotation::greedy(cost,c,o.solver == "multi-greedy");
    const auto done = Clock::now();
    const double total = rotation::score(result.layout,cost,c);
    const auto m = rotation::evaluate(result.layout,sample.truth,c.rows,c.cols);
    const double prep_ms = std::chrono::duration<double,std::milli>(ready-start).count();
    const double search_ms = std::chrono::duration<double,std::milli>(done-ready).count();

    fs::create_directories(dir);
    Layout ids(cost.size());
    std::iota(ids.begin(),ids.end(),0);
    write_ppm(dir / "shuffled.ppm",sample.puzzle,ids);
    rotation::render(dir / "result.ppm",sample.puzzle,result.layout);
    // 对齐图仅供评分与展示，保留未经真值校正的 result.ppm。
    rotation::render(dir / "aligned.ppm",sample.puzzle,
                     rotation::turn(result.layout,c.rows,c.cols,m.alignment));
    if (o.solver == "graph") {
        auto steps = csv(dir / "assembly.csv");
        steps << "merges,layout,rotation_deg\n";
        for (const auto& frame : merges) {
            steps << frame.merges << ',';
            for (auto t : frame.region) steps << t.id << ' ';
            steps << ',';
            for (auto t : frame.region) steps << t.rotation*90 << ' ';
            steps << '\n';
        }
        steps.close();
    }
    auto trace = csv(dir / "convergence.csv");
    trace << "generation,elapsed_ms,best_cost,mean_cost,layout,evaluated,rotation_deg\n";
    for (const auto& f : result.history) {
        trace << f.generation << ',' << f.elapsed_ms << ',' << f.best_cost << ',' << f.mean_cost << ',';
        for (auto t : f.best) trace << t.id << ' ';
        trace << ',' << f.evaluated << ',';
        for (auto t : f.best) trace << t.rotation * 90 << ' ';
        trace << '\n';
    }
    trace.close();
    auto layout = csv(dir / "layout.csv");
    layout << "row,col,piece_id,truth_id,rotation_deg,truth_rotation_deg\n";
    for (int i = 0; i < cost.size(); ++i) {
        auto t = result.layout[i], ref = sample.truth[i];
        layout << i/c.cols << ',' << i%c.cols << ',' << t.id << ',' << ref.id
               << ',' << t.rotation*90 << ',' << ref.rotation*90 << '\n';
    }
    layout.close();
    write_metrics(o,"image",sample.puzzle.piece_size,prep_ms,search_ms,total,
                  m.position,m.neighbor,m.complete == 1,result.timed_out,&m);
    std::cout << "Rotation: position=" << m.position << ", orientation=" << m.orientation
              << ", complete=" << m.complete << ", neighbor=" << m.neighbor
              << ", align_clockwise=" << m.alignment*90 << ", timed_out=" << result.timed_out
              << "\nSaved " << dir.string() << "\n";
}
} // namespace

void run_experiment(const Options& o) {
    const auto& c = o.config;
    const fs::path dir(o.output);
    if (fs::exists(dir) && (!fs::is_directory(dir) || !fs::is_empty(dir)))
        throw std::runtime_error("Output exists. Choose a new --out directory: " + o.output);

    if (o.rotate) return run_rotated(o);

    const bool synthetic = o.image.empty();
    const auto sample = synthetic ? make_sample(c.rows, c.cols, o.shuffle_seed)
                                  : load_ppm(o.image, c.rows, c.cols, o.shuffle_seed);
    const auto start = Clock::now();
    const auto cost = synthetic ? fixture_costs(sample, o.fixture, o.shuffle_seed)
                                : match(sample.puzzle, o.matcher, o.lambda);
    cost.validate();
    if (cost.size() != c.rows * c.cols) throw std::invalid_argument("Bad matcher output");
    const auto ready = Clock::now();
    const auto result = solve(cost, c, o.solver, o.init);
    const auto done = Clock::now();
    const auto total = calculate_cost(result.layout, cost, c.rows, c.cols);
    const auto m = evaluate(result.layout, sample.truth, c.rows, c.cols);
    const double prep_ms = std::chrono::duration<double, std::milli>(ready - start).count();
    const double search_ms = std::chrono::duration<double, std::milli>(done - ready).count();
    const std::string mode = o.solver == "demo" ? "demo" : (synthetic ? "fixture" : "image");

    fs::create_directories(dir);
    Layout input;
    for (int i = 0; i < cost.size(); ++i) input.push_back(i);
    write_ppm(dir / "shuffled.ppm", sample.puzzle, input);
    write_ppm(dir / "result.ppm", sample.puzzle, result.layout);

    auto trace = csv(dir / "convergence.csv");
    trace << "generation,elapsed_ms,best_cost,mean_cost,layout,evaluated\n";
    for (const auto& frame : result.history) {
        const double best = calculate_cost(frame.best, cost, c.rows, c.cols);
        trace << frame.generation << ',' << frame.elapsed_ms << ',' << best << ',' << frame.mean_cost << ',';
        for (int id : frame.best) trace << id << ' ';
        trace << ',' << frame.evaluated << '\n';
    }
    trace.close();

    auto layout = csv(dir / "layout.csv");
    layout << "row,col,piece_id,truth_id\n";
    for (int i = 0; i < cost.size(); ++i)
        layout << i / c.cols << ',' << i % c.cols << ',' << result.layout[i] << ','
               << sample.truth[i] << '\n';
    layout.close();

    write_metrics(o,mode,sample.puzzle.piece_size,prep_ms,search_ms,total,
                  m.position_accuracy,m.neighbor_accuracy,m.exact,result.timed_out);

    if (mode == "demo") std::cout << "DEMO: input order only; no search was run.\n";
    if (synthetic) std::cout << "FIXTURE: synthetic costs; exclude from real benchmarks.\n";
    if (mode == "image") {
        std::cout << "Grid " << c.rows << " x " << c.cols << ", tile "
                  << sample.puzzle.piece_size << " x " << sample.puzzle.piece_size
                  << ", cost=" << total << ", position=" << m.position_accuracy
                  << ", neighbor=" << m.neighbor_accuracy << ", exact=" << m.exact
                  << ", timed_out=" << result.timed_out << '\n';
    }
    std::cout << "Saved " << dir.string() << " (mode=" << mode << ")\n";
}
