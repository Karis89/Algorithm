#include "experiment.h"
#include "baseline/baseline.h"
#include "evaluation/metrics.h"
#include "genetic/genetic_solver.h"
#include "matching/matcher.h"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>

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

Solution solve(const CostMatrix& cost, const SolverConfig& c, const std::string& name) {
    if (name == "exhaustive") {
        if (cost.size() > 9) throw std::invalid_argument("Exhaustive demo limited to 9 pieces");
        return solve_exhaustive(cost, c);
    }
    if (name == "greedy") return solve_greedy(cost, c);
    if (name == "multi-greedy") return solve_multi_greedy(cost, c);
    if (name == "ga") return solve_genetic(cost, c);
    if (name == "region-ga") return solve_improved_genetic(cost, c);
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
} // namespace

void run_experiment(const Options& o) {
    const auto& c = o.config;
    const fs::path dir(o.output);
    if (fs::exists(dir) && (!fs::is_directory(dir) || !fs::is_empty(dir)))
        throw std::runtime_error("Output exists. Choose a new --out directory: " + o.output);

    const bool synthetic = o.image.empty();
    const auto sample = synthetic ? make_sample(c.rows, c.cols, o.shuffle_seed)
                                  : load_ppm(o.image, c.rows, c.cols, o.shuffle_seed);
    const auto start = Clock::now();
    const auto cost = synthetic ? fixture_costs(sample, o.fixture, o.shuffle_seed)
                                : match(sample.puzzle, o.matcher, o.lambda);
    cost.validate();
    if (cost.size() != c.rows * c.cols) throw std::invalid_argument("Bad matcher output");
    const auto ready = Clock::now();
    const auto result = solve(cost, c, o.solver);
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
    trace << "generation,elapsed_ms,best_cost,mean_cost,layout\n";
    for (const auto& frame : result.history) {
        const double best = calculate_cost(frame.best, cost, c.rows, c.cols);
        trace << frame.generation << ',' << frame.elapsed_ms << ',' << best << ',' << frame.mean_cost << ',';
        for (int id : frame.best) trace << id << ' ';
        trace << '\n';
    }
    trace.close();

    auto layout = csv(dir / "layout.csv");
    layout << "row,col,piece_id,truth_id\n";
    for (int i = 0; i < cost.size(); ++i)
        layout << i / c.cols << ',' << i % c.cols << ',' << result.layout[i] << ','
               << sample.truth[i] << '\n';
    layout.close();

    // 最后写 metrics，以便批处理识别完成的任务。
    auto out = csv(dir / "metrics.csv");
    out << "mode,image,fixture,matcher,solver,rows,cols,piece_size,shuffle_seed,seed,lambda,"
           "population,generations,mutation,time_limit_s,prep_ms,search_ms,total_cost,"
           "position_acc,neighbor_acc,exact,timed_out\n";
    out << mode << ',' << quote(o.image) << ',' << o.fixture << ',' << o.matcher << ','
        << o.solver << ',' << c.rows << ',' << c.cols << ',' << sample.puzzle.piece_size << ','
        << o.shuffle_seed << ',' << c.seed << ',' << o.lambda << ',' << c.population_size << ','
        << c.generations << ',' << c.mutation_rate << ',' << c.time_limit << ',' << prep_ms << ','
        << search_ms << ',' << total << ',' << m.position_accuracy << ',' << m.neighbor_accuracy
        << ',' << m.exact << ',' << result.timed_out << '\n';
    out.close();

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
