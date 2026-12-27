#include "rotation/oriented_puzzle.h"
#include <tuple>

namespace jigsaw::rotation {
Scores evaluate(const OrientedLayout& p, const OrientedLayout& truth, int rows, int cols) {
    const auto predicted = contacts(p,rows,cols);
    const auto actual = contacts(truth,rows,cols);
    int hits = 0;
    for (int a = 0; a < static_cast<int>(actual.size()); ++a)
        if (actual[a] > a && predicted[a] == actual[a]) ++hits;
    const int n = rows * cols, seams = 2*n-rows-cols;
    std::vector<int> expected(n);
    for (auto t : truth) expected[t.id] = t.rotation;

    // 同一个全局角度用于所有位置与朝向指标。并列时优先位置、再朝向、再小角度。
    Scores best{};
    std::tuple<int,int,int> high{-1,-1,-1};
    for (int k = 0; k < 4; k += (rows == cols ? 1 : 2)) {
        const auto aligned = turn(p,rows,cols,k);
        int positions = 0, orientations = 0, complete = 0;
        for (int i = 0; i < n; ++i) {
            bool right_id = aligned[i].id == truth[i].id;
            bool right_angle = aligned[i].rotation == expected[aligned[i].id];
            positions += right_id;
            orientations += right_angle;
            complete += right_id && right_angle;
        }
        auto quality = std::make_tuple(complete,positions,orientations);
        if (quality > high) {
            high = quality;
            best = {double(positions)/n, double(orientations)/n, double(complete)/n,
                    seams ? double(hits)/seams : 1., k};
        }
    }
    return best;
}
}
