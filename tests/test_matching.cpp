#include "matching/matcher.h"
#include "test_support.h"

using namespace jigsaw;
int main() {
    const auto s = load_ppm("data/samples/six.ppm", 2, 3, 17);
    Layout swapped = s.truth;
    swapped[2] = s.truth[3];
    swapped[3] = s.truth[2];
    auto verify = [&](const CostMatrix& c, double correct, double wrong) {
        c.validate();
        // 示例灰度复制到 R/G/B 三通道，各项均为单通道文档值的 3 倍。
        CHECK(calculate_cost(s.truth, c, 2, 3) == correct * 3);
        CHECK(calculate_cost(swapped, c, 2, 3) == wrong * 3);
    };
    Algorithms tests;
    tests.try_one([&]{ verify(compute_ssd(s.puzzle), 4550, 4150); });
    tests.try_one([&]{ verify(compute_gradient(s.puzzle), 0, 800); });
    tests.try_one([&]{
        verify(compute_fusion(s.puzzle, 0.0), 4550, 4150);
        verify(compute_fusion(s.puzzle, 0.5), 2275, 2475);
        verify(compute_fusion(s.puzzle, 1.0), 0, 800);
    });
    return tests.status();
}
