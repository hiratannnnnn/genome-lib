// Exhaustive check of ImprovedReversalIndelDistance against the exact d.
// P = common genes 1..c in identity order with P-only genes inserted
// (all positions and signs); S = every signed arrangement of 1..c plus the
// S-only genes.
// Usage: c a b [shard shards [exact]]: only P templates with index % shards
// == shard are checked; exact = ida (default) or if (InsertionFirst, Sect. 4).
#include <iostream>
#include <map>
#include <string>

#include "genome/core/genome.hpp"
#include "genome/sequeira/distance.hpp"
#include "rid_lib_options.hpp"
#include "rid_exact.hpp"
#include "rid_opt_alg3.hpp"

namespace sq = genome::sequeira;
using rid::Str;

void Print(const Str& v) {
    for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' ';
}

template <class F>
void ForEachSigned(Str base, F&& visit) {
    std::sort(base.begin(), base.end());
    do {
        const int n = static_cast<int>(base.size());
        for (int mask = 0; mask < (1 << n); ++mask) {
            Str v = base;
            for (int i = 0; i < n; ++i)
                if (mask >> i & 1) v[i] = -v[i];
            visit(v);
        }
    } while (std::next_permutation(base.begin(), base.end()));
}

int main(int argc, char** argv) {
    const int c = std::atoi(argv[1]);
    const int a = std::atoi(argv[2]);  // S-only
    const int b = std::atoi(argv[3]);  // P-only
    const int shard = argc > 5 ? std::atoi(argv[4]) : 0;
    const int shards = argc > 5 ? std::atoi(argv[5]) : 1;
    const bool insertion_first = argc > 6 && std::string(argv[6]) == "if";
    // P templates: identity of common genes with P-only genes inserted.
    std::vector<Str> ps;
    {
        Str extra;
        for (int x = 1; x <= b; ++x) extra.push_back(c + a + x);
        Str pool;
        for (int x = 1; x <= c; ++x) pool.push_back(x);
        for (int x : extra) pool.push_back(x);
        // all orders of pool where common genes stay increasing
        std::sort(pool.begin(), pool.end());
        std::set<Str> seen;
        do {
            Str common_order;
            for (int x : pool)
                if (x <= c) common_order.push_back(x);
            if (!std::is_sorted(common_order.begin(), common_order.end())) continue;
            const int n = static_cast<int>(pool.size());
            for (int mask = 0; mask < (1 << n); ++mask) {
                Str v = pool;
                bool ok = true;
                for (int i = 0; i < n; ++i)
                    if (mask >> i & 1) {
                        if (v[i] <= c) { ok = false; break; }
                        v[i] = -v[i];
                    }
                if (ok && seen.insert(v).second) ps.push_back(v);
            }
        } while (std::next_permutation(pool.begin(), pool.end()));
    }
    Str sbase;
    for (int x = 1; x <= c + a; ++x) sbase.push_back(x);
    long count = 0, gaps = 0;
    std::map<std::pair<int, int>, long> by_d;  // (d, alg3-d) -> count
    double worst = 0;
    for (std::size_t pi = 0; pi < ps.size(); ++pi) {
        if (static_cast<int>(pi % static_cast<std::size_t>(shards)) != shard) continue;
        const Str& p = ps[pi];
        ForEachSigned(sbase, [&](const Str& s) {
            ++count;
            const auto gs = genome::Genome::FromSigned(s);
            const auto gp = genome::Genome::FromSigned(p);
            const int lb = rid::LowerBound(s, p).lb;
            const int alg = static_cast<int>(sq::ImprovedReversalIndelDistance(gs, gp, rid::LibOptions()).operations.size());
            int d = lb;
            if (alg > lb) d = insertion_first ? rid::InsertionFirst(s, p, alg) : rid::IdaDistance(s, p);
            by_d[{d, alg - d}]++;
            if (alg != d) ++gaps;
            if (d > 0 && static_cast<double>(alg) / d > worst) {
                worst = static_cast<double>(alg) / d;
                std::cout << "worst " << alg << "/" << d << " lb=" << lb << " S=";
                Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
            }
        });
    }
    std::cout << "c=" << c << " a=" << a << " b=" << b << " shard " << shard << '/' << shards << " [" << rid::LibOptionsName() << "]" << " instances " << count
              << " alg3!=d " << gaps << " worst " << worst << '\n';
    for (auto& [k, v] : by_d)
        if (k.second > 0) std::cout << "  d=" << k.first << " excess=" << k.second << ": " << v << '\n';
}
