#pragma once
#include "core/solver.h"
#include <array>
#include <chrono>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <limits>

namespace jigsaw {
// Opposite directions are paired by d ^ 1.
enum Direction { Right, Left, Down, Up };
inline constexpr int dx[] = {1,-1,0,0}, dy[] = {0,0,1,-1};
inline int neighbor(int i,int d,int rows,int cols) {
    int x=i%cols+dx[d], y=i/cols+dy[d];
    return x<0 || x>=cols || y<0 || y>=rows ? -1 : y*cols+x;
}
inline double edge(const CostMatrix& c,int a,int b,int d) {
    switch(d) {
        case Right: return c.right(a,b);
        case Left: return c.left(a,b);
        case Down: return c.down(a,b);
        default: return c.up(a,b);
    }
}
struct Choice {
    int id=-1;
    double first=std::numeric_limits<double>::infinity(), second=first;
    double confidence() const {
        return std::isinf(second) ? 1. : (second-first)/(second+1e-15);
    }
};
using Choices=std::vector<std::array<Choice,4>>;
// 超时返回空表，调用方不能使用未完整计算的最近邻。
template<class Stop>
inline Choices nearest(const CostMatrix& cost, Stop stop) {
    Choices t(cost.size());
    for(int a=0;a<cost.size();++a) for(int d=0;d<4;++d) {
        if(d==0 && stop()) return {};
        auto& best=t[a][d];
        for(int b=0;b<cost.size();++b) if(a!=b) {
            double v=edge(cost,a,b,d);
            if(v<best.first) {
                best={b,v,best.first};
            } else best.second=std::min(best.second,v);
        }
    }
    return t;
}
inline Choices nearest(const CostMatrix& cost) {
    return nearest(cost, [] { return false; });
}
inline Layout identity(const CostMatrix& c,const SolverConfig& cfg) {
    if(checked_count(cfg.rows,cfg.cols)!=c.size() || !(cfg.time_limit>0))
        throw std::invalid_argument("Invalid grid or time budget");
    Layout p(c.size());
    std::iota(p.begin(),p.end(),0);
    return p;
}
struct Timer {
    using Clock=std::chrono::steady_clock;
    Clock::time_point start=Clock::now();
    double ms() const {
        return std::chrono::duration<double,std::milli>(Clock::now()-start).count();
    }
    bool expired(const SolverConfig& c) const {return ms()>=1000*c.time_limit;}
};
}
