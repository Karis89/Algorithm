#pragma once
#include "core/solver.h"
#include <cmath>
#include <iostream>
#include <limits>

#define CHECK(condition) do { if (!(condition)) throw std::runtime_error( \
    std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": " #condition); } while (false)

template<class F> void expect_invalid(F f) {
    try { f(); }
    catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("Expected invalid_argument");
}

// 对每个尚未实现的函数显式标记 TODO，其他异常仍然导致失败。
struct Algorithms {
    int skipped = 0;
    template<class F> void try_one(F test) {
        try { test(); }
        catch (const jigsaw::NotImplemented& e) {
            std::cout << "[TODO] " << e.what() << '\n';
            ++skipped;
        }
    }
    int status() const { return skipped ? 77 : 0; }
};
