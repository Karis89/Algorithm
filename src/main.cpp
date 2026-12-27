#include "experiment.h"
#include <cmath>
#include <iostream>
#include <set>

namespace {
void help() {
    std::cout << R"(JigsawSolver - square tiles
  --rotate                         independent quarter turns, requires --image
  --rotation-seed 29               independent tile rotation seed
  Rotation mode: greedy, multi-greedy, graph or region-ga (default), default matcher fusion.
  --fixture easy|normal|hard|flat   synthetic costs (default easy)
  --image FILE.ppm                 real pixels, overrides default fixture
  --matcher ssd|gradient|fusion     image only (default ssd)
  --solver demo|exhaustive|greedy|multi-greedy|graph|ga|region-ga
  --rows 2 --cols 3                or --grid N for square puzzles
  --shuffle-seed 17 --seed 42      data seed and independent solver seed
  --population 40 --generations 50 --mutation 0.05 --lambda 0.5 --time-limit 5
  --init random|mixed              region-ga: random or graph + greedy + random
  --init greedy-mixed              --rotate region-ga: greedy + random, without graph
  --local-search 0|1               region-ga: try one swap (+ orientation pass with --rotate)
  --out results/demo               choose an empty directory for each run
Try --fixture hard --grid 5 --solver region-ga --init mixed --local-search 1

Use --image FILE.ppm --matcher fusion --solver multi-greedy to solve from pixels.
Exhaustive search supports at most 9 tiles. Demo keeps input order.
)";
}

int integer(const std::string& s, int low = 1) {
    std::size_t consumed = 0;
    int value = std::stoi(s, &consumed);
    if (consumed != s.size() || value < low) throw std::invalid_argument("Invalid integer: " + s);
    return value;
}

double real(const std::string& s) {
    std::size_t consumed = 0;
    const double value = std::stod(s, &consumed);
    if (consumed != s.size() || !std::isfinite(value))
        throw std::invalid_argument("Invalid number: " + s);
    return value;
}

Options parse(int argc, char** argv) {
    Options o;
    auto& c = o.config;
    std::set<std::string> keys;
    for (int i = 1; i < argc; ++i) {
        const std::string key = argv[i];
        if (!keys.insert(key).second)
            throw std::invalid_argument("Duplicate option: " + key);
        if (key == "--rotate") { o.rotate = true; continue; }
        if (i + 1 >= argc)
            throw std::invalid_argument("Missing value or duplicate option: " + key);
        const std::string v = argv[++i];
        if (v.empty()) throw std::invalid_argument("Empty value for " + key);
        if (key == "--grid") c.rows = c.cols = integer(v);
        else if (key == "--rows") c.rows = integer(v);
        else if (key == "--cols") c.cols = integer(v);
        else if (key == "--seed") c.seed = integer(v, 0);
        else if (key == "--shuffle-seed") o.shuffle_seed = integer(v, 0);
        else if (key == "--rotation-seed") o.rotation_seed = integer(v, 0);
        else if (key == "--population") c.population_size = integer(v, 2);
        else if (key == "--generations") c.generations = integer(v);
        else if (key == "--mutation") c.mutation_rate = real(v);
        else if (key == "--lambda") o.lambda = real(v);
        else if (key == "--time-limit") c.time_limit = real(v);
        else if (key == "--solver") o.solver = v;
        else if (key == "--init") o.init = v;
        else if (key == "--local-search") {
            if (v != "0" && v != "1") throw std::invalid_argument("Expected --local-search 0 or 1");
            c.local_search = v == "1";
        }
        else if (key == "--image") o.image = v;
        else if (key == "--matcher") o.matcher = v;
        else if (key == "--fixture") o.fixture = v;
        else if (key == "--out") o.output = v;
        else throw std::invalid_argument("Unknown option: " + key);
    }
    if (keys.count("--grid") && (keys.count("--rows") || keys.count("--cols")))
        throw std::invalid_argument("Use --grid OR --rows/--cols");
    jigsaw::checked_count(c.rows, c.cols);
    if (o.rotate) {
        if (o.image.empty()) throw std::invalid_argument("--rotate requires --image");
        if (!keys.count("--solver")) o.solver = "region-ga";
        if (!keys.count("--matcher")) o.matcher = "fusion";
        if (o.matcher != "ssd" && o.matcher != "gradient" && o.matcher != "fusion")
            throw std::invalid_argument("Unknown matcher: " + o.matcher);
        if (o.solver != "region-ga" && o.solver != "greedy" && o.solver != "multi-greedy" &&
            o.solver != "graph")
            throw std::invalid_argument("--rotate supports greedy, multi-greedy, graph or region-ga");
    } else if (keys.count("--rotation-seed"))
        throw std::invalid_argument("--rotation-seed requires --rotate");
    if (o.init != "random" && o.init != "mixed" && !(o.rotate && o.init == "greedy-mixed"))
        throw std::invalid_argument("Expected --init random, mixed, or greedy-mixed with --rotate");
    if (o.solver != "region-ga" && (keys.count("--init") || keys.count("--local-search")))
        throw std::invalid_argument("--init and --local-search require region-ga");
    if (c.time_limit <= 0 || c.mutation_rate < 0 || c.mutation_rate > 1 ||
        o.lambda < 0 || o.lambda > 1)
        throw std::invalid_argument("Expected positive time limit and probabilities in [0,1]");
    if (o.rotate && o.matcher == "ssd") o.lambda = 0;
    if (o.rotate && o.matcher == "gradient") o.lambda = 1;
    if (o.image.empty()) {
        if (!o.matcher.empty()) throw std::invalid_argument("--matcher needs --image");
        if (o.fixture.empty()) o.fixture = "easy";
    } else {
        if (!o.fixture.empty()) throw std::invalid_argument("--image and --fixture are exclusive");
        if (o.matcher.empty()) o.matcher = "ssd";
    }
    return o;
}
} // namespace

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--help") { help(); return 0; }
        run_experiment(parse(argc, argv));
        return 0;
    } catch (const jigsaw::NotImplemented& e) {
        std::cerr << e.what() << " (see README.md)\n";
        return 3;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
