#include "genome/algorithms/reversal.hpp"

#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <stdexcept>

namespace genome::algorithms {

namespace {

class DisjointSets {
public:
    explicit DisjointSets(std::size_t size) : parent_(size) {
        std::iota(parent_.begin(), parent_.end(), std::size_t{0});
    }
    std::size_t Find(std::size_t x) {
        while (parent_[x] != x) {
            parent_[x] = parent_[parent_[x]];
            x = parent_[x];
        }
        return x;
    }
    void Unite(std::size_t a, std::size_t b) { parent_[Find(a)] = Find(b); }

private:
    std::vector<std::size_t> parent_;
};

void ValidateSignedPermutation(std::span<const int> values) {
    std::vector<bool> seen(values.size() + 1, false);
    for (const int value : values) {
        const std::size_t label =
            static_cast<std::size_t>(std::abs(static_cast<long long>(value)));
        if (label == 0 || label > values.size() || seen[label]) {
            throw std::invalid_argument(
                "expected a signed permutation of 1..n");
        }
        seen[label] = true;
    }
}

// Number of blocks of `label` in the circular sequence `blocks` (which has no
// two equal neighbours, circularly).
std::size_t CountBlocks(const std::vector<std::size_t>& blocks,
                        std::size_t label) {
    return static_cast<std::size_t>(
        std::count(blocks.begin(), blocks.end(), label));
}

}  // namespace

ReversalAnalysis AnalyzeReversals(std::span<const int> values) {
    ValidateSignedPermutation(values);
    const std::size_t n = values.size();
    const std::size_t length = 2 * n + 2;

    // Extended unsigned image: 0, (2x-1, 2x) for +x, (2x, 2x-1) for -x, 2n+1.
    // Black edges join positions 2i, 2i+1; gray edges join values 2k, 2k+1.
    std::vector<std::size_t> image(length);
    image[0] = 0;
    image[length - 1] = length - 1;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t x =
            static_cast<std::size_t>(std::abs(static_cast<long long>(values[i])));
        image[2 * i + 1] = values[i] > 0 ? 2 * x - 1 : 2 * x;
        image[2 * i + 2] = values[i] > 0 ? 2 * x : 2 * x - 1;
    }
    std::vector<std::size_t> position(length);
    for (std::size_t p = 0; p < length; ++p) {
        position[image[p]] = p;
    }

    // Cycles of the breakpoint graph.
    constexpr std::size_t kNone = static_cast<std::size_t>(-1);
    std::vector<std::size_t> cycle_of(length, kNone);
    std::vector<std::size_t> cycle_size;
    for (std::size_t start = 0; start < length; ++start) {
        if (cycle_of[start] != kNone) {
            continue;
        }
        const std::size_t id = cycle_size.size();
        cycle_size.push_back(0);
        std::size_t current = start;
        do {
            const std::size_t black = current ^ 1U;
            cycle_of[current] = id;
            cycle_of[black] = id;
            cycle_size[id] += 2;
            current = position[image[black] ^ 1U];
        } while (current != start);
    }

    // Components: cycles joined by overlapping gray edges.
    struct Interval {
        std::size_t left;
        std::size_t right;
    };
    std::vector<Interval> gray(n + 1);
    for (std::size_t k = 0; k <= n; ++k) {
        const std::size_t a = position[2 * k];
        const std::size_t b = position[2 * k + 1];
        gray[k] = {std::min(a, b), std::max(a, b)};
    }
    DisjointSets components(cycle_size.size());
    for (std::size_t a = 0; a <= n; ++a) {
        for (std::size_t b = a + 1; b <= n; ++b) {
            const Interval& x = gray[a];
            const Interval& y = gray[b];
            if ((x.left < y.left && y.left < x.right && x.right < y.right) ||
                (y.left < x.left && x.left < y.right && y.right < x.right)) {
                components.Unite(cycle_of[x.left], cycle_of[y.left]);
            }
        }
    }
    std::vector<bool> oriented(cycle_size.size(), false);
    std::vector<bool> trivial(cycle_size.size(), true);
    for (std::size_t id = 0; id < cycle_size.size(); ++id) {
        if (cycle_size[id] > 2) {
            trivial[components.Find(id)] = false;
        }
    }
    for (const Interval& edge : gray) {
        if ((edge.left + edge.right) % 2 == 0) {
            oriented[components.Find(cycle_of[edge.left])] = true;
        }
    }

    // Unoriented components in circular order, consecutive repeats removed.
    std::vector<std::size_t> blocks;
    for (std::size_t p = 0; p < length; ++p) {
        const std::size_t root = components.Find(cycle_of[p]);
        if (trivial[root] || oriented[root]) {
            continue;
        }
        if (blocks.empty() || blocks.back() != root) {
            blocks.push_back(root);
        }
    }
    if (blocks.size() > 1 && blocks.front() == blocks.back()) {
        blocks.pop_back();
    }

    // A hurdle occupies one block; it is a super hurdle if removing it merges
    // the two blocks of its neighbour into one (creating a new hurdle).
    std::vector<std::size_t> hurdles;
    std::size_t super_hurdles = 0;
    for (std::size_t i = 0; i < blocks.size(); ++i) {
        const std::size_t label = blocks[i];
        if (CountBlocks(blocks, label) != 1) {
            continue;
        }
        hurdles.push_back(label);
        if (blocks.size() >= 3) {
            const std::size_t left = blocks[(i + blocks.size() - 1) % blocks.size()];
            const std::size_t right = blocks[(i + 1) % blocks.size()];
            if (left == right && CountBlocks(blocks, left) == 2) {
                ++super_hurdles;
            }
        }
    }

    ReversalAnalysis analysis;
    analysis.size = n;
    analysis.cycles = cycle_size.size();
    analysis.hurdles = hurdles.size();
    analysis.fortress = hurdles.size() % 2 == 1 && hurdles.size() >= 3 &&
                        super_hurdles == hurdles.size();
    analysis.distance = n + 1 - analysis.cycles + analysis.hurdles +
                        (analysis.fortress ? 1 : 0);
    return analysis;
}

std::size_t ReversalDistance(std::span<const int> values) {
    return AnalyzeReversals(values).distance;
}

std::vector<int> ApplyReversal(std::span<const int> values, Reversal reversal) {
    if (reversal.first > reversal.last || reversal.last >= values.size()) {
        throw std::invalid_argument("reversal out of range");
    }
    std::vector<int> result(values.begin(), values.end());
    std::reverse(result.begin() + static_cast<std::ptrdiff_t>(reversal.first),
                 result.begin() + static_cast<std::ptrdiff_t>(reversal.last) + 1);
    for (std::size_t i = reversal.first; i <= reversal.last; ++i) {
        result[i] = -result[i];
    }
    return result;
}

namespace {

// Reversals suggested by oriented gray edges: a gray edge joining image
// positions a < b with a + b even is split off by reversing the genes between
// its endpoints.  Neighbouring ranges are included so that the exact check in
// SortByReversals does not depend on the boundary convention.
std::vector<Reversal> SuggestedReversals(std::span<const int> values) {
    const std::size_t n = values.size();
    const std::size_t length = 2 * n + 2;
    std::vector<std::size_t> image(length);
    image[0] = 0;
    image[length - 1] = length - 1;
    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t x =
            static_cast<std::size_t>(std::abs(static_cast<long long>(values[i])));
        image[2 * i + 1] = values[i] > 0 ? 2 * x - 1 : 2 * x;
        image[2 * i + 2] = values[i] > 0 ? 2 * x : 2 * x - 1;
    }
    std::vector<std::size_t> position(length);
    for (std::size_t p = 0; p < length; ++p) {
        position[image[p]] = p;
    }
    std::vector<Reversal> result;
    for (std::size_t k = 0; k <= n; ++k) {
        const std::size_t a = std::min(position[2 * k], position[2 * k + 1]);
        const std::size_t b = std::max(position[2 * k], position[2 * k + 1]);
        if ((a + b) % 2 != 0) {
            continue;
        }
        // Gene i occupies image positions 2i + 1 and 2i + 2.
        const long long first = static_cast<long long>(a) / 2;
        const long long last = (static_cast<long long>(b) - 1) / 2;
        for (const long long f : {first - 1, first, first + 1}) {
            for (const long long l : {last - 1, last, last + 1}) {
                if (f >= 0 && l < static_cast<long long>(n) && f <= l) {
                    result.push_back({static_cast<std::size_t>(f),
                                      static_cast<std::size_t>(l)});
                }
            }
        }
    }
    return result;
}

}  // namespace

std::vector<Reversal> SortByReversals(std::span<const int> values) {
    std::vector<int> current(values.begin(), values.end());
    std::size_t distance = ReversalDistance(current);
    std::vector<Reversal> sequence;
    const auto try_reversal = [&](Reversal reversal) {
        std::vector<int> next = ApplyReversal(current, reversal);
        if (ReversalDistance(next) + 1 != distance) {
            return false;
        }
        current = std::move(next);
        sequence.push_back(reversal);
        --distance;
        return true;
    };
    while (distance > 0) {
        bool advanced = false;
        // Fast path: O(n) candidates from oriented gray edges.
        for (const Reversal& reversal : SuggestedReversals(current)) {
            if (try_reversal(reversal)) {
                advanced = true;
                break;
            }
        }
        // Hurdles (no oriented edge helps): try every reversal.
        for (std::size_t first = 0; first < current.size() && !advanced;
             ++first) {
            for (std::size_t last = first; last < current.size(); ++last) {
                if (try_reversal({first, last})) {
                    advanced = true;
                    break;
                }
            }
        }
        if (!advanced) {
            throw std::logic_error("no reversal decreases the distance");
        }
    }
    return sequence;
}

}  // namespace genome::algorithms
