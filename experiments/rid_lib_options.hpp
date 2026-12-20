// Options of ImprovedReversalIndelDistance for the experiments, read from the
// environment so every tool checks the same configuration:
//   RID_THREE=0/1  merge_three_runs    RID_LDS=0/1  limited_discrepancy
//   RID_BUDGET=n   max_search_nodes    RID_BOUND=n  max_bound_nodes
//   (unset: the library defaults)
#ifndef RID_LIB_OPTIONS_HPP
#define RID_LIB_OPTIONS_HPP
#include <cstdlib>
#include <string>
#include "genome/sequeira/distance.hpp"
namespace rid {
inline genome::sequeira::ImprovedRidOptions LibOptions() {
    genome::sequeira::ImprovedRidOptions o;
    auto flag = [](const char* name, bool& out) { if (const char* v = std::getenv(name)) out = std::string(v) == "1"; };
    flag("RID_THREE", o.merge_three_runs);
    flag("RID_LDS", o.limited_discrepancy);
    if (const char* b = std::getenv("RID_BUDGET")) o.max_search_nodes = std::stoul(b);
    if (const char* b = std::getenv("RID_BOUND")) o.max_bound_nodes = std::stoul(b);
    return o;
}
inline std::string LibOptionsName() {
    const auto o = LibOptions();
    return "three=" + std::to_string(o.merge_three_runs) + " lds=" + std::to_string(o.limited_discrepancy) +
           " budget=" + std::to_string(o.max_search_nodes) + " bound=" + std::to_string(o.max_bound_nodes);
}
}  // namespace rid
#endif
