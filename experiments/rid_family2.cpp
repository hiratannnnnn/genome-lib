// k framed copies of S=1 3 2 4 6 5 7, P=1 2 3 -9 4 -8 5 6 7; frames 1 and 7
// are shared between consecutive copies.
#include <iostream>
#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;
int main(int, char** argv) {
    const int k = std::atoi(argv[1]);
    Str s{1}, p{1};
    for (int i = 0; i < k; ++i) {
        auto m = [&](int x) {
            const int a = std::abs(x);
            const int y = a == 7 ? 10 * (i + 1) + 1 : 10 * i + a;
            return x > 0 ? y : -y;
        };
        for (int x : {3, 2, 4, 6, 5, 7}) s.push_back(m(x));
        for (int x : {2, 3, -9, 4, -8, 5, 6, 7}) p.push_back(m(x));
    }
    const int lb = rid::LowerBound(s, p).lb;
    std::cout << "k " << k << " lb " << lb << " best-lb-alg3 " << rid::BestAlgorithm3(s, p) << std::flush
              << " insertion-first " << rid::InsertionFirst(s, p, 7 * k) << '\n';
}
