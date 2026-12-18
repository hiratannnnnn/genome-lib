// The 4/3 family: k framed copies of S=+2 +5 +3 -4 +1, P=+1 +2 +3 +4 +6 +5 +7
// (frames play the role of the boundaries 0 and 8).
#include <iostream>
#include "rid_remrun.hpp"
using rid::Str;
int main(int, char** argv) {
    const int kmax = std::atoi(argv[1]);
    for (int k = 1; k <= kmax; ++k) {
        Str s, p, good, bad;
        auto push = [&](std::initializer_list<int> xs, Str& v, int base) {
            for (int x : xs) v.push_back(x > 0 ? x + base : x - base);
        };
        for (int i = 0; i < k; ++i) {
            const int base = 8 * i;
            for (Str* v : {&s, &p, &good, &bad}) v->push_back(base + 0 + 100000);  // frame placeholder
            push({2, 5, 3, -4, 1}, s, base);
            push({1, 2, 3, 4, 6, 5, 7}, p, base);
            push({2, 5, 3, -4, 1, 6, 7}, good, base);
            push({2, 5, 3, -4, 6, 7, 1}, bad, base);
        }
        for (Str* v : {&s, &p, &good, &bad}) v->push_back(100000 + 8 * k);
        // frames: use labels 1000+i
        for (Str* v : {&s, &p, &good, &bad})
            for (int& x : *v) if (x >= 100000) x = 1000 + (x - 100000) / 8;
        const int lb = rid::LowerBound(s, p).lb;
        const int g = k + rid::ReversalOnly(good, p), b = k + rid::ReversalOnly(bad, p);
        std::cout << "k=" << k << " lb=" << lb << " good=" << g << " bad=" << b << " ratio=" << double(b) / g;
        if (k <= 2) {
            const auto [lo, hi] = rid::RemRunRange(s, p);
            std::cout << " remrun-range=[" << lo << "," << hi << "]";
        }
        std::cout << std::endl;
    }
}
