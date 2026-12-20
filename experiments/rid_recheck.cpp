// Re-check ImprovedReversalIndelDistance (options from rid_lib_options.hpp)
// against instances with known exact distance, as dumped by rid_validate
// (RID_DUMP): lines "d | S | P".  Usage: rid_recheck file...
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include "genome/sequeira/distance.hpp"
#include "rid_lib_options.hpp"
using Str = std::vector<int>;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
int main(int argc, char** argv) {
    namespace sq = genome::sequeira;
    const auto options = rid::LibOptions();
    for (int f = 1; f < argc; ++f) {
        std::ifstream in(argv[f]);
        std::string line;
        long count = 0, miss = 0;
        double total = 0, worst = 0;
        while (std::getline(in, line)) {
            const auto a = line.find('|'), b = line.find('|', a + 1);
            if (a == std::string::npos || b == std::string::npos) continue;
            const int d = std::stoi(line.substr(0, a));
            const Str s = Parse(line.substr(a + 1, b - a - 1)), p = Parse(line.substr(b + 1));
            const auto t0 = std::chrono::steady_clock::now();
            const auto r = sq::ImprovedReversalIndelDistance(genome::Genome::FromSigned(s), genome::Genome::FromSigned(p), options);
            const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
            total += sec; worst = std::max(worst, sec); ++count;
            if (static_cast<int>(r.operations.size()) != d) { ++miss; std::cout << "MISS " << r.operations.size() << " d " << d << " :" << line.substr(a) << std::endl; }
        }
        std::cout << argv[f] << " [" << rid::LibOptionsName() << "] instances " << count << " miss " << miss
                  << " time total " << total << "s max " << worst << "s" << std::endl;
    }
}
