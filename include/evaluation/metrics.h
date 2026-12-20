#pragma once
#include "core/puzzle.h"

namespace jigsaw {
struct Metrics {
    double position_accuracy;
    double neighbor_accuracy;
    bool exact;
};

Metrics evaluate(const Layout& layout, const Layout& truth, int rows, int cols);
}
