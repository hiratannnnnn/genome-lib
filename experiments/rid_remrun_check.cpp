#include <iostream>
#include <sstream>
#include "genome/sequeira/distance.hpp"
#include "rid_remrun.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int argc, char** argv) {
    const Str s = Parse(argv[1]), p = Parse(argv[2]);
    const auto [lo, hi] = rid::RemRunRange(s, p);
    std::cout << "lb " << rid::LowerBound(s, p).lb << " d " << rid::IdaDistance(s, p) << " remrun-range [" << lo << ", "
              << hi << "] lb-decreasing [" << rid::BestAlgorithm3(s, p) << ", " << rid::WorstAlgorithm3(s, p) << "]\n";
    (void)argc;
}
