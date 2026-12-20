#pragma once

#include "core/puzzle.h"
#include <string>

namespace jigsaw {
class CostMatrix {
public:
    explicit CostMatrix(int count);
    int size() const { return n_; }
    double right(int a, int b) const;
    double down(int a, int b) const;
    double left(int a, int b) const { return right(b, a); }
    double up(int a, int b) const { return down(b, a); }
    void set_right(int a, int b, double cost);
    void set_down(int a, int b, double cost);
    void validate() const; // 对角线 +inf，其他项必须非负且有限
private:
    int n_;
    std::vector<double> right_, down_;
    std::size_t index(int a, int b) const;
};

// 仅用于开发，按已知相邻关系人工合成。实际图像实验严禁使用。
CostMatrix fixture_costs(const Sample& sample, const std::string& level, std::uint32_t seed);
} // namespace jigsaw
