// Exact distance with an optimal sequence, and the insertion-first optimum.
#include <iostream>
#include <sstream>
#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    const int lb = rid::LowerBound(s, p).lb;
    const int d = rid::IdaDistance(s, p);
    std::cout << "lb " << lb << " d " << d << " best-lb-alg3 " << rid::BestAlgorithm3(s, p)
              << " insertion-first " << rid::InsertionFirst(s, p, d + 2) << '\n';
    // reconstruct: greedy descent using exact distances
    std::set<int> pl; for (int x : p) pl.insert(std::abs(x));
    const auto p_only = rid::POnly(s, p);
    Str cur = s; int left = d; Print(cur); std::cout << '\n';
    while (left > 0) {
        bool done = false;
        rid::ForEachMove(cur, pl, p_only, [&](Str r) {
            if (done) return;
            if (rid::LowerBound(r, p).lb > left - 1) return;
            if (rid::IdaDistance(r, p) == left - 1) { cur = r; done = true; }
        });
        --left; Print(cur); std::cout << '\n';
    }
}
