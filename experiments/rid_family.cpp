// The 5/4 family: k framed copies of the gadget S=-1 +3 +2, P=+1 +4 +2 +3.
// Good REM_RUN choice per gadget: insert +4 after +3 (S' = -1 +3 +4 +2);
// bad choice (also allowed by the paper: any black edge of S in the cycle):
// insert +4 after -1 (S' = -1 +4 +3 +2).
#include <iostream>
#include "genome/algorithms/reversal.hpp"
#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"
using rid::Str;
int main() {
    for (int k = 1; k <= 12; ++k) {
        Str s, p, good, bad;
        int base = 0;
        auto frame = [&](int x) { for (Str* v : {&s, &p, &good, &bad}) v->push_back(x); };
        for (int i = 0; i < k; ++i) {
            frame(base + 1);
            const int a = base + 2, b = base + 3, c = base + 4, q = base + 5;
            for (int x : {-a, c, b}) s.push_back(x);
            for (int x : {a, q, b, c}) p.push_back(x);
            for (int x : {-a, c, q, b}) good.push_back(x);
            for (int x : {-a, q, c, b}) bad.push_back(x);
            base += 5;
        }
        frame(base + 1);
        const int lb = rid::LowerBound(s, p).lb;
        // each single insertion must decrease lb by one (checked gadget-wise)
        Str partial = s;
        bool valid = true;
        for (int i = 0; i < k; ++i) {
            // apply gadget i's bad insertion to `partial`
            const int a = 5 * i + 2, q = 5 * i + 5;
            auto it = std::find(partial.begin(), partial.end(), -a);
            const int before = rid::LowerBound(partial, p).lb;
            partial.insert(it + 1, q);
            valid &= rid::LowerBound(partial, p).lb == before - 1;
        }
        valid &= partial == bad;
        const int t_good = k + rid::ReversalOnly(good, p);
        const int t_bad = k + rid::ReversalOnly(bad, p);
        std::cout << "k=" << k << " n=" << s.size() << " lb=" << lb << " good=" << t_good
                  << " bad=" << t_bad << " ratio=" << double(t_bad) / t_good
                  << " each-step-lb-1=" << valid << '\n';
    }
}
