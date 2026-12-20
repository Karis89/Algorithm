#include "evaluation/metrics.h"
#include "test_support.h"

using namespace jigsaw;
int main() {
    const Layout truth{0,1,2,3,4,5,6,7};
    const auto m = evaluate({1,2,3,0,5,6,7,4}, truth, 2, 4);
    CHECK(!m.exact && m.position_accuracy == 0 && m.neighbor_accuracy == 0.8);
    const auto example = evaluate({0,1,3,2,4,5}, {0,1,2,3,4,5}, 2, 3);
    CHECK(example.position_accuracy == 4.0/6 && example.neighbor_accuracy == 3.0/7);
    CHECK(evaluate({0}, {0}, 1, 1).neighbor_accuracy == 1);
    CHECK(evaluate(truth, truth, 2, 4).exact);
    expect_invalid([]{ evaluate({0,0}, {0,1}, 1, 2); });
}
