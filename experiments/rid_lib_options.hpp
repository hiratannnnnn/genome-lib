// Options of ImprovedReversalIndelDistance for the experiments, read from the
// environment so every tool checks the same configuration:
//   RID_THREE=1   merge_three_runs     RID_LDS=1   limited_discrepancy
//   RID_BUDGET=n  max_search_nodes
#ifndef RID_LIB_OPTIONS_HPP
#define RID_LIB_OPTIONS_HPP
#include <cstdlib>
#include <string>
#include "genome/sequeira/distance.hpp"
namespace rid {
inline genome::sequeira::ImprovedRidOptions LibOptions() {
    genome::sequeira::ImprovedRidOptions o;
    auto flag = [](const char* name) { const char* v = std::getenv(name); return v != nullptr && std::string(v) == "1"; };
    o.merge_three_runs = flag("RID_THREE");
    o.limited_discrepancy = flag("RID_LDS");
    if (const char* b = std::getenv("RID_BUDGET")) o.max_search_nodes = std::stoul(b);
    return o;
}
inline std::string LibOptionsName() {
    const auto o = LibOptions();
    return "three=" + std::to_string(o.merge_three_runs) + " lds=" + std::to_string(o.limited_discrepancy) +
           " budget=" + std::to_string(o.max_search_nodes);
}
}  // namespace rid
#endif
