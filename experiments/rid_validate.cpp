// Validate the greedy (move set: REM_RUN + run blocks anywhere + pairs of
// run blocks; value: 1 + default Algorithm 3) against the exact distance.
// gen 0: evolve identity by random reversals and block indels.
// gen 1: framed reversed blocks (hurdles) + scattered exclusive genes.
// gen 2: random signed permutation + clustered exclusive blocks.
#include <iostream>
#include <random>
#include "rid_moves.hpp"
#include "genome/sequeira/distance.hpp"
#include "rid_lib_options.hpp"
#include "rid_gen.hpp"
#include "rid_opt_alg3.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <memory>
using rid::Str;
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
int main(int, char** argv) {
    const int gen = std::atoi(argv[1]), trials = std::atoi(argv[2]), n = std::atoi(argv[3]), k = std::atoi(argv[4]);
    std::mt19937_64 rng(std::atoll(argv[5]));
    int libmiss = 0, libvalid = 0; int alg3miss = 0, hist[6] = {};
    double lib_seconds = 0, lib_max_seconds = 0;
    // RID_DUMP=file: append "d | S | P" per instance, to re-check variants cheaply.
    std::unique_ptr<std::ofstream> dump;
    if (const char* path = std::getenv("RID_DUMP")) dump = std::make_unique<std::ofstream>(path, std::ios::app);
    for (int t = 0; t < trials; ++t) {
        auto [s, p] = rid::Generate(gen, n, k, rng);
        const int lb = rid::LowerBound(s, p).lb;
        const int a3 = rid::Alg3Total(s, p);
        const auto t0 = std::chrono::steady_clock::now();
        const auto r = genome::sequeira::ImprovedReversalIndelDistance(
            genome::Genome::FromSigned(s), genome::Genome::FromSigned(p), rid::LibOptions());
        const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        lib_seconds += sec; lib_max_seconds = std::max(lib_max_seconds, sec);
        const int lib = static_cast<int>(r.operations.size());
        // Exact value from the insertion-first normal form (Sect. 4).
        const int d = lib > lb ? rid::InsertionFirst(s, p, lib) : lb;
        if (lib != d) {
            ++libmiss;
            std::cout << "LIBMISS " << lib << " d " << d << " S="; Print(s); std::cout << " P="; Print(p); std::cout << std::endl;
        }
        if (genome::sequeira::ApplyOperations(s, r.operations) == p) ++libvalid;
        if (dump) { *dump << d << " | "; for (int x : s) *dump << x << ' '; *dump << "| "; for (int x : p) *dump << x << ' '; *dump << std::endl; }
        hist[std::min(5, d - lb)]++;
        alg3miss += a3 != d;
    }
    std::cout << "gen " << gen << " n " << n << " k " << k << " trials " << trials << " [" << rid::LibOptionsName() << "] alg3!=d " << alg3miss << " lib!=d " << libmiss << " lib-valid " << libvalid
              << " lib-time total " << lib_seconds << "s max " << lib_max_seconds << "s d-lb:";
    for (int h : hist) std::cout << ' ' << h;
    std::cout << std::endl;
}
