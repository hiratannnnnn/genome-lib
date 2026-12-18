#include "genome/sequeira/replica_free_diagram.hpp"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>

#include "genome/sequeira/gain.hpp"

namespace genome::sequeira {

ReplicaFreeDiagram::ReplicaFreeDiagram(std::span<const int> s,
                                       std::span<const int> p) {
    int max_label = 0;
    for (const auto values : {s, p}) {
        for (const int x : values) {
            if (x == 0) {
                throw std::invalid_argument("gene labels must be nonzero");
            }
            max_label = std::max(max_label, std::abs(x));
        }
    }
    for (int k = 0; k < 2; ++k) {
        const std::span<const int> values = k == 0 ? s : p;
        extended_[k].reserve(values.size() + 2);
        extended_[k].push_back(0);
        extended_[k].insert(extended_[k].end(), values.begin(), values.end());
        extended_[k].push_back(max_label + 1);
        position_[k].assign(static_cast<std::size_t>(max_label) + 2, -1);
        for (std::size_t i = 0; i < extended_[k].size(); ++i) {
            int& slot = position_[k][static_cast<std::size_t>(
                std::abs(extended_[k][i]))];
            if (slot != -1) {
                throw std::invalid_argument("strings must not have replicas");
            }
            slot = static_cast<int>(i);
        }
    }
    offset_ = static_cast<int>(2 * extended_[0].size());

    for (int k = 0; k < 2; ++k) {
        breakpoint_[k].assign(extended_[k].size(), 0);
    }
    int common = 0;
    for (const int x : s) {
        common += position_[1][static_cast<std::size_t>(std::abs(x))] >= 0;
    }
    const int total = offset_ + static_cast<int>(2 * extended_[1].size());
    std::vector<char> seen(static_cast<std::size_t>(total), 0);
    for (int start = 0; start < total; ++start) {
        const Vertex v = At(start);
        const int last = static_cast<int>(extended_[v.genome].size()) - 1;
        if ((v.pos == 0 && v.side == 0) || (v.pos == last && v.side == 1) ||
            seen[static_cast<std::size_t>(start)]) {
            continue;
        }
        std::vector<int> cycle;
        int current = start;
        do {
            const int black = Black(current);
            cycle.push_back(current);
            cycle.push_back(black);
            seen[static_cast<std::size_t>(current)] = 1;
            seen[static_cast<std::size_t>(black)] = 1;
            current = Alternate(black);
        } while (current != start);
        // Runs: switches between genomes in the cyclic sequence of reds.
        std::vector<int> reds;
        for (std::size_t i = 1; i < cycle.size(); i += 2) {
            if (IsRed(cycle[i])) {
                reds.push_back(At(cycle[i]).genome);
            }
        }
        if (!reds.empty()) {
            std::size_t changes = 0;
            for (std::size_t i = 0; i < reds.size(); ++i) {
                changes += reds[i] != reds[(i + 1) % reds.size()];
            }
            total_lambda_ += IndelPotential(changes == 0 ? 1 : changes);
        }
        // A conserved adjacency is a cycle of one black edge in each string
        // joined by two gray edges.
        if (cycle.size() > 4 || !reds.empty()) {
            for (std::size_t i = 0; i < cycle.size(); i += 2) {
                const Vertex a = At(cycle[i]);
                const Vertex b = At(cycle[i + 1]);
                breakpoint_[a.genome][static_cast<std::size_t>(
                    std::min(a.pos, b.pos))] = 1;
            }
        }
        cycles_.push_back(std::move(cycle));
    }
    lower_bound_ = common + 2 - 1 - static_cast<int>(cycles_.size()) +
                   static_cast<int>(total_lambda_);
}

bool ReplicaFreeDiagram::IsBreakpoint(GenomeSide side,
                                      std::size_t position) const {
    const std::vector<char>& flags =
        breakpoint_[side == GenomeSide::kS ? 0 : 1];
    if (position + 1 >= flags.size()) {
        throw std::out_of_range("no black edge at this position");
    }
    return flags[position] != 0;
}

int ReplicaFreeDiagram::Id(int genome, int pos, int side) const noexcept {
    return (genome == 0 ? 0 : offset_) + 2 * pos + side;
}

ReplicaFreeDiagram::Vertex ReplicaFreeDiagram::At(int id) const noexcept {
    const int genome = id >= offset_ ? 1 : 0;
    const int local = id - (genome == 0 ? 0 : offset_);
    return {genome, local / 2, local % 2};
}

int ReplicaFreeDiagram::Extremity(const Vertex& v) const noexcept {
    const bool forward =
        extended_[v.genome][static_cast<std::size_t>(v.pos)] >= 0;
    return (v.side == 0) == forward ? -1 : 1;
}

int ReplicaFreeDiagram::Black(int id) const noexcept {
    const Vertex v = At(id);
    return v.side == 1 ? Id(v.genome, v.pos + 1, 0)
                       : Id(v.genome, v.pos - 1, 1);
}

bool ReplicaFreeDiagram::IsRed(int id) const noexcept {
    const Vertex v = At(id);
    const int label = std::abs(extended_[v.genome][static_cast<std::size_t>(v.pos)]);
    return position_[1 - v.genome][static_cast<std::size_t>(label)] < 0;
}

int ReplicaFreeDiagram::Alternate(int id) const noexcept {
    const Vertex v = At(id);
    const int label =
        std::abs(extended_[v.genome][static_cast<std::size_t>(v.pos)]);
    const int other = position_[1 - v.genome][static_cast<std::size_t>(label)];
    if (other < 0) {
        return Id(v.genome, v.pos, 1 - v.side);  // red edge
    }
    const Vertex twin{1 - v.genome, other, 0};
    const int extremity = Extremity(v);
    const bool forward =
        extended_[twin.genome][static_cast<std::size_t>(other)] >= 0;
    return Id(twin.genome, other, (extremity < 0) == forward ? 0 : 1);
}

RemRunInsertion ReplicaFreeDiagram::InsertionAt(const std::vector<int>& v,
                                                std::size_t black,
                                                int run_genome) const {
    const std::size_t n = v.size();
    const Vertex u = At(v[black]);
    const Vertex w = At(v[(black + 1) % n]);
    struct Red {
        int label;
        int entry;
        int exit;
    };
    std::vector<Red> run;
    for (std::size_t step = 0; step < n / 2; ++step) {
        const std::size_t i = (black + 1 + 2 * step) % n;
        if (!IsRed(v[i])) {
            continue;
        }
        const Vertex entry = At(v[i]);
        if (entry.genome != run_genome) {
            break;
        }
        const Vertex exit = At(v[(i + 1) % n]);
        run.push_back({std::abs(extended_[entry.genome][static_cast<std::size_t>(entry.pos)]),
                       Extremity(entry), Extremity(exit)});
    }
    RemRunInsertion insertion{run_genome == 0 ? GenomeSide::kP : GenomeSide::kS,
                              0, {}};
    const bool left_to_right =
        u.pos < w.pos || (u.pos == w.pos && u.side < w.side);
    if (left_to_right) {
        // u | Q_k ... Q_1 | w, each gene read from its exit extremity.
        for (auto it = run.rbegin(); it != run.rend(); ++it) {
            insertion.genes.push_back(it->exit < 0 ? it->label : -it->label);
        }
    } else {
        // w | Q_1 ... Q_k | u, each gene read from its entry extremity.
        for (const Red& red : run) {
            insertion.genes.push_back(red.entry < 0 ? red.label : -red.label);
        }
    }
    insertion.position = static_cast<std::size_t>(std::min(u.pos, w.pos));
    return insertion;
}

std::vector<RemRunInsertion> ReplicaFreeDiagram::RemRuns(
    bool first_only) const {
    std::vector<RemRunInsertion> result;
    for (const std::vector<int>& cycle : cycles_) {
        for (const bool reversed : {false, true}) {
            std::vector<int> v = cycle;
            if (reversed) {
                std::reverse(v.begin(), v.end());
            }
            const std::size_t n = v.size();
            std::vector<std::pair<std::size_t, int>> reds;
            for (std::size_t i = 1; i < n; i += 2) {
                if (IsRed(v[i])) {
                    reds.emplace_back(i, At(v[i]).genome);
                }
            }
            if (reds.empty()) {
                break;
            }
            bool multiple_runs = false;
            for (std::size_t k = 0; k < reds.size(); ++k) {
                const auto& next = reds[(k + 1) % reds.size()];
                if (reds[k].second != next.second) {
                    multiple_runs = true;
                    result.push_back(
                        InsertionAt(v, (reds[k].first + 1) % n, next.second));
                    if (first_only) {
                        return result;
                    }
                }
            }
            if (!multiple_runs) {
                const int run_genome = reds.front().second;
                for (std::size_t k = 0; k < n; k += 2) {
                    if (At(v[k]).genome != run_genome) {
                        result.push_back(InsertionAt(v, k, run_genome));
                        if (first_only) {
                            return result;
                        }
                    }
                }
            }
        }
    }
    if (!first_only) {
        std::vector<RemRunInsertion> unique;
        for (RemRunInsertion& run : result) {
            const bool seen = std::any_of(
                unique.begin(), unique.end(), [&](const RemRunInsertion& o) {
                    return o.side == run.side && o.position == run.position &&
                           o.genes == run.genes;
                });
            if (!seen) {
                unique.push_back(std::move(run));
            }
        }
        return unique;
    }
    return result;
}

}  // namespace genome::sequeira
