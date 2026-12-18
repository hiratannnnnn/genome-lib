// For one instance, list every lb-decreasing single-block insertion and the
// best total reachable after it.
#include <iostream>
#include <sstream>

#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"

using rid::Str;

Str Parse(const std::string& text) {
    std::istringstream in(text);
    Str v;
    int x;
    while (in >> x) v.push_back(x);
    return v;
}
void Print(const Str& v) {
    for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' ';
}

int main(int argc, char** argv) {
    const Str s = Parse(argv[1]);
    const Str p = Parse(argv[2]);
    const auto here = rid::LowerBound(s, p);
    std::cout << "lb " << here.lb << " cycles " << here.cycles << " lambda "
              << here.lambda << " d " << rid::IdaDistance(s, p) << " best-alg3 "
              << rid::BestAlgorithm3(s, p) << '\n';
    rid::ForEachInsertion(s, rid::Missing(s, p), [&](const Str& s2) {
        if (rid::LowerBound(s2, p).lb != here.lb - 1) return;
        std::cout << "S <- ";
        Print(s2);
        std::cout << " => " << 1 + rid::BestAlgorithm3(s2, p) << '\n';
    });
    rid::ForEachInsertion(p, rid::Missing(p, s), [&](const Str& p2) {
        if (rid::LowerBound(s, p2).lb != here.lb - 1) return;
        std::cout << "P <- ";
        Print(p2);
        std::cout << " => " << 1 + rid::BestAlgorithm3(s, p2) << '\n';
    });
}
