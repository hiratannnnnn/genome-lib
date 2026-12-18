#include <iostream>
#include <sstream>
#include "rid_remrun.hpp"
#include "genome/algorithms/reversal.hpp"
using rid::Str;
Str Parse(const std::string& t) { std::istringstream in(t); Str v; int x; while (in >> x) v.push_back(x); return v; }
void Print(const Str& v) { for (int x : v) std::cout << (x > 0 ? "+" : "") << x << ' '; }
void Tree(const Str& s, const Str& p, int depth) {
    const auto parts = rid::LowerBound(s, p);
    if (parts.lambda == 0) {
        std::unordered_map<int,int> rank; for (size_t i=0;i<p.size();++i) rank[std::abs(p[i])]=(p[i]>0?1:-1)*int(i+1);
        Str perm; for (int x: s) perm.push_back((x>0?1:-1)*rank[std::abs(x)]);
        const auto a = genome::algorithms::AnalyzeReversals(perm);
        std::cout << std::string(depth*2,' ') << "final S'="; Print(s); std::cout << " P'="; Print(p);
        std::cout << " rev=" << a.distance << " (cycles " << a.cycles << " hurdles " << a.hurdles << " fortress " << a.fortress << ")\n";
        return;
    }
    rid::ForEachRemRun(s, p, [&](const Str& s2, const Str& p2) {
        std::cout << std::string(depth*2,' ') << (s2 != s ? "S<- " : "P<- "); Print(s2 != s ? s2 : p2); std::cout << '\n';
        Tree(s2, p2, depth + 1);
    });
}
int main(int, char** argv) { Tree(Parse(argv[1]), Parse(argv[2]), 0); }
