#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "genome/core/genome.hpp"
#include "genome/sequeira/distance.hpp"
#include "genome/sequeira/genetic_algorithm.hpp"
#include "genome/sequeira/random_packings.hpp"
#include "genome/sequeira/replica_free_diagram.hpp"

using genome::Genome;
using namespace genome::sequeira;

namespace {

int failures = 0;

void Check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

template <class Exception, class Function>
void CheckThrows(Function&& function, const std::string& message) {
    try {
        function();
        Check(false, message);
    } catch (const Exception&) {
        Check(true, message);
    } catch (...) {
        Check(false, message + " (wrong exception)");
    }
}

std::vector<std::size_t> PackingSignature(const CyclePacking& packing) {
    std::vector<std::size_t> result;
    result.reserve(packing.GetGraph().VertexCount());
    for (std::size_t i = 0; i < packing.GetGraph().VertexCount(); ++i) {
        const std::optional<EdgeId> edge = packing.SelectedEdge(VertexId{i});
        result.push_back(edge ? edge->value : packing.GetGraph().EdgeCount());
    }
    return result;
}

void TestGenome() {
    const Genome parsed = Genome::Parse(" +1\t-2 -2\n+3 ");
    Check(parsed.Size() == 4, "parse signed genome");
    Check(parsed.CountLabel(2) == 2, "count duplicate labels");
    Check(parsed.SignedGene(1) == -2, "preserve orientation");
    std::ostringstream display;
    display << parsed;
    Check(display.str() == "+1 -2 -2 +3", "stable genome display");
    Check(Genome::Parse("").Size() == 0, "parse empty genome");

    for (const std::string text :
         {"0", "-0", "+", "word", "1x", "2147483648", "-2147483648"}) {
        CheckThrows<std::invalid_argument>([&] { (void)Genome::Parse(text); },
                                           "reject malformed token " + text);
    }
    Genome copy = parsed;
    Genome moved = std::move(copy);
    Check(std::equal(moved.Genes().begin(),
                     moved.Genes().end(),
                     parsed.Genes().begin(),
                     parsed.Genes().end()),
          "Genome has value semantics");
}

struct ReferenceCase {
    const char* s;
    const char* p;
    std::size_t vertices;
    std::size_t edges;
    std::size_t unmatched;
    std::size_t gain;
    std::size_t trials;
    std::uint64_t seed;
};

void TestReferenceCases() {
    const std::array cases{
        ReferenceCase{"+1 +2 +3", "+1 +2 +3", 16, 14, 0, 4, 6, 11},
        ReferenceCase{"+1 +2 +3 +4", "+1 -3 -2 +4", 20, 18, 0, 4, 6, 22},
        ReferenceCase{"+1 +2 +1 -2 +3", "+1 -2 +1 +2 +3", 24, 30, 0, 4, 8, 33},
        ReferenceCase{"+1 +2 +2 +3", "+2 -3 +4", 18, 15, 3, 2, 8, 44},
        ReferenceCase{
            "+1 -2 -2 -1 -2 +3", "+2 +2 -1 +2 -4 +3", 28, 38, 2, 4, 10, 42},
    };
    for (std::size_t case_index = 0; case_index < cases.size(); ++case_index) {
        const ReferenceCase& fixture = cases[case_index];
        const Genome s = Genome::Parse(fixture.s);
        const Genome p = Genome::Parse(fixture.p);
        const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
        const std::string prefix =
            "reference case " + std::to_string(case_index + 1);
        Check(graph.IsValid(), prefix + " graph valid");
        Check(graph.VertexCount() == fixture.vertices,
              prefix + " vertex count");
        Check(graph.EdgeCount() == fixture.edges,
              prefix + " candidate edge count");

        std::mt19937_64 rng(fixture.seed);
        RandomPackingGenerator generator(graph, rng);
        const CyclePacking packing = generator.Run({fixture.trials});
        Check(packing.IsValidComplete(), prefix + " complete packing valid");
        Check(packing.SelectedRedCount() == fixture.unmatched,
              prefix + " unmatched count");
        Check(packing.Cycles().size() == fixture.gain,
              prefix + " reference gain");
        for (std::size_t i = 0; i < s.Size(); ++i) {
            const std::optional<OccurrenceIndex> partner =
                packing.Partner(GenomeSide::kS, OccurrenceIndex{i});
            if (partner) {
                Check(s.Genes()[i].label == p.Genes()[partner->value].label,
                      prefix + " matched labels agree");
            }
        }
    }
}

void TestEmptyAndOneSided() {
    for (const auto& [s_text, p_text, expected_red] :
         std::array{std::tuple{"", "", std::size_t{0}},
                    std::tuple{"+1", "", std::size_t{1}},
                    std::tuple{"", "-1 +2", std::size_t{2}}}) {
        const Genome s = Genome::Parse(s_text);
        const Genome p = Genome::Parse(p_text);
        const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
        std::mt19937_64 rng(7);
        RandomPackingGenerator generator(graph, rng);
        CyclePacking packing(graph);
        generator.Complete(packing);
        Check(packing.IsValidComplete(), "empty/one-sided packing valid");
        Check(packing.SelectedRedCount() == expected_red,
              "empty/one-sided red count");
    }
}

void TestOptionsAndReproducibility() {
    const Genome s = Genome::Parse("+1 -2 -2 -1 -2 +3");
    const Genome p = Genome::Parse("+2 +2 -1 +2 -4 +3");
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    std::mt19937_64 rng_a(2024);
    std::mt19937_64 rng_b(2024);
    RandomPackingGenerator a(graph, rng_a);
    RandomPackingGenerator b(graph, rng_b);
    const CyclePacking packing_a = a.Run({32});
    const CyclePacking packing_b = b.Run({32});
    Check(PackingSignature(packing_a) == PackingSignature(packing_b),
          "same engine state reproduces packing");

    std::mt19937_64 rng_zero(1);
    RandomPackingGenerator zero(graph, rng_zero);
    CheckThrows<std::invalid_argument>([&] { (void)zero.Run({0}); },
                                       "reject trials=0");

    std::mt19937_64 rng_custom(2);
    RandomPackingGenerator custom(
        graph, rng_custom, [](const CyclePacking& packing) {
            return -CycleCountGain(packing);
        });
    Check(custom.Run({4}).IsValidComplete(), "accept custom gain function");
    CheckThrows<std::out_of_range>(
        [&] {
            (void)packing_a.Partner(GenomeSide::kS, OccurrenceIndex{s.Size()});
        },
        "reject invalid occurrence index");
}

std::uint32_t NextRandom(std::uint32_t& state) {
    state = state * 1664525U + 1013904223U;
    return state;
}

void TestGeneratedSmallGenomes() {
    std::uint32_t state = 12345U;
    for (std::size_t test = 0; test < 200; ++test) {
        const std::size_t s_len = NextRandom(state) % 7U;
        const std::size_t p_len = NextRandom(state) % 7U;
        std::vector<int> s_values(s_len);
        std::vector<int> p_values(p_len);
        const auto fill = [&](std::vector<int>& values) {
            for (int& value : values) {
                value = 1 + static_cast<int>(NextRandom(state) % 3U);
                if ((NextRandom(state) & 1U) != 0) {
                    value = -value;
                }
            }
        };
        fill(s_values);
        fill(p_values);
        const Genome s = Genome::FromSigned(s_values);
        const Genome p = Genome::FromSigned(p_values);
        std::size_t expected_red = 0;
        for (int label = 1; label <= 3; ++label) {
            const std::size_t a = s.CountLabel(label);
            const std::size_t b = p.CountLabel(label);
            expected_red += a > b ? a - b : b - a;
        }
        const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
        std::mt19937_64 rng(test + 1);
        RandomPackingGenerator generator(graph, rng);
        const CyclePacking packing = generator.Run({8});
        Check(packing.IsValidComplete(),
              "generated packing valid #" + std::to_string(test));
        Check(packing.SelectedRedCount() == expected_red,
              "generated red count #" + std::to_string(test));
    }
}


Genome RandomGenome(std::uint32_t& state, std::size_t max_len, int labels) {
    std::vector<int> values(NextRandom(state) % (max_len + 1));
    for (int& value : values) {
        value = 1 + static_cast<int>(NextRandom(state) %
                                     static_cast<std::uint32_t>(labels));
        if ((NextRandom(state) & 1U) != 0) {
            value = -value;
        }
    }
    return Genome::FromSigned(values);
}

std::size_t ExpectedRed(const Genome& s, const Genome& p, int labels) {
    std::size_t expected = 0;
    for (int label = 1; label <= labels; ++label) {
        const std::size_t a = s.CountLabel(label);
        const std::size_t b = p.CountLabel(label);
        expected += a > b ? a - b : b - a;
    }
    return expected;
}

void TestIndelPotentialGain() {
    // Same table as Siqueira2024/Examples.lean.
    const std::array<std::size_t, 6> expected{0, 1, 2, 2, 3, 3};
    for (std::size_t runs = 0; runs < expected.size(); ++runs) {
        Check(IndelPotential(runs) == expected[runs], "indel potential table");
    }

    const Genome same = Genome::Parse("+1 -3 +2 +4");
    const AdjacencyGraph same_graph = AdjacencyGraph::Build(same, same);
    std::mt19937_64 rng(5);
    RandomPackingGenerator generator(same_graph, rng);
    const CyclePacking balanced = generator.Run({4});
    Check(TotalIndelPotential(balanced) == 0, "no runs without indels");
    Check(IndelPotentialGain(balanced) == CycleCountGain(balanced),
          "gain equals cycle count without indels");

    const AdjacencyGraph one_red = AdjacencyGraph::Build(
        Genome::Parse("+1 +2 +3"), Genome::Parse("+1 +3"));
    RandomPackingGenerator one_red_generator(one_red, rng);
    const CyclePacking single = one_red_generator.Run({1});
    Check(TotalIndelPotential(single) == 1, "one deleted gene: one run");
    Check(IndelPotentialGain(single) == CycleCountGain(single) - 1,
          "one deleted gene: gain = |H| - 1");

    std::uint32_t state = 777U;
    for (std::size_t test = 0; test < 200; ++test) {
        const Genome s = RandomGenome(state, 7, 3);
        const Genome p = RandomGenome(state, 7, 3);
        const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
        std::mt19937_64 engine(test);
        RandomPackingGenerator random(graph, engine);
        const CyclePacking packing = random.Run({1});
        std::size_t red_in_cycles = 0;
        for (const AlternatingCycle& cycle : packing.Cycles()) {
            const std::size_t runs = CycleRunCount(packing, cycle);
            Check(runs <= 1 || runs % 2 == 0,
                  "runs are 0, 1 or even #" + std::to_string(test));
            for (std::size_t i = 1; i < cycle.vertices.size(); i += 2) {
                red_in_cycles +=
                    graph.GetEdge(*packing.SelectedEdge(cycle.vertices[i]))
                        .kind == EdgeKind::kRed;
            }
            Check(runs <= red_in_cycles + 1, "runs bounded by red edges");
        }
        Check(red_in_cycles == packing.SelectedRedCount(),
              "every red edge lies on a cycle #" + std::to_string(test));
    }
}

void TestTryAddCycle() {
    const Genome s = Genome::Parse("+1 -2 -2 -1 -2 +3");
    const Genome p = Genome::Parse("+2 +2 -1 +2 -4 +3");
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    std::mt19937_64 rng(11);
    RandomPackingGenerator generator(graph, rng);
    const CyclePacking full = generator.Run({1});

    CyclePacking copy(graph);
    for (std::size_t i = 0; i < full.Cycles().size(); ++i) {
        Check(copy.TryAddCycle(full, i), "re-adding own cycles succeeds");
    }
    Check(copy.IsValidComplete(), "re-added packing complete");
    Check(PackingSignature(copy) == PackingSignature(full),
          "re-added packing identical");
    const std::vector<std::size_t> before = PackingSignature(copy);
    Check(!copy.TryAddCycle(full, 0), "covered cycle rejected");
    Check(PackingSignature(copy) == before, "rejection leaves packing intact");

    const AdjacencyGraph other = AdjacencyGraph::Build(s, p);
    CyclePacking foreign(other);
    CheckThrows<std::invalid_argument>(
        [&] { (void)foreign.TryAddCycle(full, 0); }, "reject foreign graph");
}

void TestCrossoverAndMutation() {
    std::uint32_t state = 4242U;
    for (std::size_t test = 0; test < 100; ++test) {
        const Genome s = RandomGenome(state, 8, 3);
        const Genome p = RandomGenome(state, 8, 3);
        const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
        std::mt19937_64 rng(test + 100);
        RandomPackingGenerator generator(graph, rng);
        GeneticAlgorithm ga(graph, rng);
        const CyclePacking a = generator.Run({1});
        const CyclePacking b = generator.Run({1});
        const std::string id = " #" + std::to_string(test);

        const CyclePacking child = ga.Crossover(a, b);
        Check(child.IsValidComplete(), "crossover is a packing" + id);
        Check(child.SelectedRedCount() == ExpectedRed(s, p, 3),
              "crossover red count" + id);
        Check(PackingSignature(ga.Crossover(a, a)) == PackingSignature(a),
              "crossover with itself is identity" + id);

        Check(PackingSignature(ga.Mutate(a, 0.0)) == PackingSignature(a),
              "mutation rate 0 is identity" + id);
        Check(ga.Mutate(a, 0.5).IsValidComplete(), "mutation is a packing" + id);
        Check(ga.Mutate(a, 1.0).IsValidComplete(), "full mutation valid" + id);
    }
}

void TestGeneticAlgorithm() {
    const Genome s = Genome::Parse("+1 -2 -2 -1 -2 +3 +5 -4");
    const Genome p = Genome::Parse("+2 +2 -1 +2 -4 +3 -5");
    const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
    const GeneticAlgorithmOptions options{200, 20, 0.2};

    std::mt19937_64 rng_a(2024);
    std::mt19937_64 rng_b(2024);
    const GeneticAlgorithmResult a = GeneticAlgorithm(graph, rng_a).Run(options);
    const GeneticAlgorithmResult b = GeneticAlgorithm(graph, rng_b).Run(options);
    Check(a.best.IsValidComplete(), "GA returns a packing");
    Check(PackingSignature(a.best) == PackingSignature(b.best),
          "GA reproducible");
    Check(a.best_gain == IndelPotentialGain(a.best), "GA reports its gain");
    Check(a.generated == 200, "GA generates r individuals");
    Check(a.best_gain_per_generation.size() == 10, "GA generation count");
    Check(std::is_sorted(a.best_gain_per_generation.begin(),
                         a.best_gain_per_generation.end()),
          "elitism: best gain is non-decreasing");
    Check(a.best_gain == a.best_gain_per_generation.back(),
          "best of M equals best of last generation");

    std::mt19937_64 rng(1);
    GeneticAlgorithm ga(graph, rng);
    CheckThrows<std::invalid_argument>(
        [&] { (void)ga.Run({10, 0, 0.2}); }, "reject p = 0");
    CheckThrows<std::invalid_argument>(
        [&] { (void)ga.Run({10, 5, 1.5}); }, "reject m > 1");
    Check(ga.Run({1, 3, 0.2}).best_gain_per_generation.size() == 1,
          "r <= p keeps only P_0");

    std::uint32_t state = 99U;
    for (std::size_t test = 0; test < 30; ++test) {
        const Genome gs = RandomGenome(state, 8, 4);
        const Genome gp = RandomGenome(state, 8, 4);
        const AdjacencyGraph g = AdjacencyGraph::Build(gs, gp);
        std::mt19937_64 engine(test);
        const GeneticAlgorithmResult r =
            GeneticAlgorithm(g, engine).Run({40, 8, 0.3});
        Check(r.best.IsValidComplete() &&
                  r.best.SelectedRedCount() == ExpectedRed(gs, gp, 4),
              "generated GA case #" + std::to_string(test));
    }
}

std::vector<int> SignedValuesOf(const Genome& genome) {
    std::vector<int> values;
    for (std::size_t i = 0; i < genome.Size(); ++i) {
        values.push_back(genome.SignedGene(i));
    }
    return values;
}

// A string without replicas over a random subset of {1..labels}.
Genome RandomReplicaFree(std::mt19937_64& rng, int labels, double keep) {
    std::vector<int> values;
    std::bernoulli_distribution take(keep);
    for (int label = 1; label <= labels; ++label) {
        if (take(rng)) {
            values.push_back((rng() & 1U) != 0 ? label : -label);
        }
    }
    std::shuffle(values.begin(), values.end(), rng);
    return Genome::FromSigned(values);
}

void TestDistance() {
    // Figure 5: inserting Q = (+1 +7 -9) to the right of +2 in P is one
    // REM_RUN, so lb drops by exactly one (Lemma 1).
    const Genome s = Genome::Parse("-10 +2 +1 -4 +9 -7 +5");
    const Genome p = Genome::Parse("+2 +3 -8 +4 +5 -6");
    const Genome p_after = Genome::Parse("+2 +1 +7 -9 +3 -8 +4 +5 -6");
    Check(RidLowerBound(s, p_after) + 1 == RidLowerBound(s, p),
          "Figure 5 insertion decreases lb by one");
    const Genome same = Genome::Parse("+1 -2 +3");
    Check(RidLowerBound(same, same) == 0, "lb of equal strings is 0");
    Check(!FindRemRun(same, same), "no run without indels");
    CheckThrows<std::invalid_argument>(
        [&] { (void)RidLowerBound(Genome::Parse("+1 +1"), same); },
        "reject replicas");

    std::mt19937_64 rng(31);
    for (std::size_t test = 0; test < 300; ++test) {
        const int labels = 2 + static_cast<int>(test % 12);
        const Genome a = RandomReplicaFree(rng, labels, 0.7);
        const Genome b = RandomReplicaFree(rng, labels, 0.7);
        const std::string id = " #" + std::to_string(test);
        const AdjacencyGraph graph = AdjacencyGraph::Build(a, b);
        std::mt19937_64 engine(test);
        RandomPackingGenerator generator(graph, engine);
        const std::size_t potential =
            TotalIndelPotential(generator.Run({1}));

        RidResult result;
        try {
            result = ReversalIndelDistance(a, b);
        } catch (const std::exception& error) {
            Check(false, std::string("Algorithm 3 failed: ") + error.what() +
                             id);
            continue;
        }
        Check(ApplyOperations(SignedValuesOf(a), result.operations) ==
                  SignedValuesOf(b),
              "Algorithm 3 transforms S into P" + id);
        Check(result.indels == potential, "number of indels = sum lambda" + id);
        const int total = static_cast<int>(result.operations.size());
        Check(result.lower_bound <= total, "lb is a lower bound" + id);
        Check(2 * total <= 3 * result.lower_bound,
              "Theorem 1: at most 1.5 lb" + id);
    }
}

void TestImprovedDistance() {
    // Exact distances below were computed by brute force
    // (experiments/rid_exact.hpp); see docs/sequeira/findings_rid.md.
    struct Known {
        const char* s;
        const char* p;
        int exact;
    };
    const std::array<Known, 5> known{{
        // Two runs merged into one insertion (+9 -8) beat any REM_RUN choice.
        {"+1 +3 +2 +4 +6 +5 +7", "+1 +2 +3 -9 +4 -8 +5 +6 +7", 7},
        {"-1 +3 +2", "+1 +4 +2 +3", 4},
        {"+2 +5 +3 -4 +1", "+1 +2 +3 +4 +6 +5 +7", 6},
        {"-10 +2 +1 -4 +9 -7 +5", "+2 +3 -8 +4 +5 -6", 5},
        // The greedy alone gives 16 here; the tie search finds 15.
        {"+1 +3 +2 +4 +6 +5 -16 +7 +9 +8 +10 -17 +12 +11 +13",
         "+1 +2 -15 +3 +4 +5 -18 +6 +7 +14 +8 +9 +10 +11 +12 +13", 15},
    }};
    for (const Known& k : known) {
        const Genome s = Genome::Parse(k.s);
        const Genome p = Genome::Parse(k.p);
        const RidResult improved = ImprovedReversalIndelDistance(s, p);
        const std::string id = std::string(" for ") + k.s;
        Check(static_cast<int>(improved.operations.size()) == k.exact,
              "improved algorithm is optimal" + id);
        Check(ApplyOperations(SignedValuesOf(s), improved.operations) ==
                  SignedValuesOf(p),
              "improved result transforms S into P" + id);
    }
    // Misses of the earlier options (findings_rid.md 6.3), solved by
    // merge_three_runs (first) and limited_discrepancy (second).
    const ImprovedRidOptions extended;  // the defaults
    ImprovedRidOptions earlier;         // the defaults before 2026-12-20
    earlier.merge_three_runs = false;
    earlier.limited_discrepancy = false;
    earlier.max_bound_nodes = 0;
    const std::array<Known, 2> misses{{
        {"+1 +2 +3 +4 +5 +22 +7 +6 +8 +10 +9 +11 +13 +12 +18 +14 +16 -21 +15 "
         "+17",
         "+1 +2 +3 +4 +5 +6 +7 -20 +8 +9 +10 +11 +12 -19 +13 +14 +23 +15 +16 "
         "+17",
         15},
        {"+1 +4 +3 +26 +2 -21 +5 +7 +6 +8 +11 +10 +9 +12 +15 +14 +23 +13 +16 "
         "+24 +18 +17 +19 +20",
         "+1 +2 +3 +4 +5 +6 +22 +7 +8 +9 +10 +11 +12 +13 +14 +15 +16 +17 +18 "
         "+25 +19 +20",
         19},
    }};
    for (const Known& k : known) {
        const Genome s = Genome::Parse(k.s);
        const Genome p = Genome::Parse(k.p);
        Check(static_cast<int>(
                  ImprovedReversalIndelDistance(s, p, extended).operations.size()) ==
                  k.exact,
              std::string("extended options stay optimal for ") + k.s);
    }
    for (const Known& k : misses) {
        const Genome s = Genome::Parse(k.s);
        const Genome p = Genome::Parse(k.p);
        const RidResult improved = ImprovedReversalIndelDistance(s, p, extended);
        const std::string id = std::string(" for ") + k.s;
        Check(static_cast<int>(improved.operations.size()) == k.exact,
              "extended options are optimal" + id);
        Check(ApplyOperations(SignedValuesOf(s), improved.operations) ==
                  SignedValuesOf(p),
              "extended result transforms S into P" + id);
        Check(static_cast<int>(
                  ImprovedReversalIndelDistance(s, p, earlier).operations.size()) ==
                  k.exact + 1,
              "earlier options miss by one" + id);
    }
    // Four hurdle motifs of miss A ("1231", findings_rid.md 8.5): two-run
    // moves reach lb = d = 16, but the ranking and tie search alone return
    // 17; the branch and bound finds 16.
    {
        const Genome s = Genome::Parse(
            "+1 +14 +3 +2 +4 +6 +5 +16 +7 +9 -18 +8 +10 +20 +12 +11 +13");
        const Genome p = Genome::Parse(
            "+1 +2 +3 -15 +4 +5 -17 +6 +7 +19 +8 +9 +10 +11 +12 -21 +13");
        const RidResult improved = ImprovedReversalIndelDistance(s, p);
        Check(improved.operations.size() == 16 && improved.certified_optimal,
              "branch and bound reaches lb on four hurdle motifs");
        Check(ApplyOperations(SignedValuesOf(s), improved.operations) ==
                  SignedValuesOf(p),
              "branch and bound result transforms S into P");
        ImprovedRidOptions no_bound;
        no_bound.max_bound_nodes = 0;
        Check(ImprovedReversalIndelDistance(s, p, no_bound).operations.size() ==
                  17,
              "without branch and bound the four motifs miss by one");
    }

    const RidResult rem_run = ReversalIndelDistance(
        Genome::Parse(known[0].s), Genome::Parse(known[0].p));
    Check(rem_run.operations.size() == 8 && !rem_run.certified_optimal,
          "REM_RUN alone needs 8 operations on the merge example");

    std::mt19937_64 rng(77);
    for (std::size_t test = 0; test < 300; ++test) {
        const int labels = 2 + static_cast<int>(test % 12);
        const Genome a = RandomReplicaFree(rng, labels, 0.7);
        const Genome b = RandomReplicaFree(rng, labels, 0.7);
        const std::string id = " #" + std::to_string(test);
        const std::vector<int> av = SignedValuesOf(a);
        const std::vector<int> bv = SignedValuesOf(b);
        const ReplicaFreeDiagram diagram(av, bv);
        Check(diagram.LowerBound() == RidLowerBound(a, b),
              "fast diagram lb = graph lb" + id);
        const auto key = [](const std::vector<RemRunInsertion>& runs) {
            std::vector<std::tuple<int, std::size_t, std::vector<int>>> k;
            for (const RemRunInsertion& r : runs) {
                k.emplace_back(static_cast<int>(r.side), r.position, r.genes);
            }
            std::sort(k.begin(), k.end());
            return k;
        };
        Check(key(diagram.RemRuns(false)) == key(AllRemRuns(a, b)),
              "fast diagram REM_RUNs = graph REM_RUNs" + id);
        const RidResult base = ReversalIndelDistance(a, b);
        const RidResult improved = ImprovedReversalIndelDistance(a, b);
        Check(ApplyOperations(av, improved.operations) == bv,
              "improved result transforms S into P" + id);
        Check(improved.operations.size() <= base.operations.size(),
              "improved is never longer than Algorithm 3" + id);
        Check(improved.lower_bound <=
                  static_cast<int>(improved.operations.size()),
              "lb is a lower bound" + id);
        Check(improved.certified_optimal ==
                  (static_cast<int>(improved.operations.size()) ==
                   improved.lower_bound),
              "certified iff total = lb" + id);
    }
}

void TestOrthologPipeline() {
    std::uint32_t state = 2026U;
    for (std::size_t test = 0; test < 100; ++test) {
        const Genome s = RandomGenome(state, 9, 4);
        const Genome p = RandomGenome(state, 9, 4);
        const std::string id = " #" + std::to_string(test);
        const AdjacencyGraph graph = AdjacencyGraph::Build(s, p);
        std::mt19937_64 rng(test);
        const GeneticAlgorithmResult ga =
            GeneticAlgorithm(graph, rng).Run({40, 8, 0.2});
        const ReplicaFreePair pair = RelabelByPacking(s, p, ga.best);
        Check(RidLowerBound(pair.s, pair.p) ==
                  static_cast<int>(pair.matched) + 1 - ga.best_gain,
              "lb = |Sigma_SP| - 1 - gain after relabeling" + id);
        const RidResult rid = ReversalIndelDistance(pair.s, pair.p);
        Check(ApplyOperations(SignedValuesOf(pair.s), rid.operations) ==
                  SignedValuesOf(pair.p),
              "pipeline result transforms S into P" + id);
    }
}

}  // namespace

int main() {
    TestGenome();
    TestReferenceCases();
    TestEmptyAndOneSided();
    TestOptionsAndReproducibility();
    TestGeneratedSmallGenomes();
    TestIndelPotentialGain();
    TestTryAddCycle();
    TestCrossoverAndMutation();
    TestGeneticAlgorithm();
    TestDistance();
    TestImprovedDistance();
    TestOrthologPipeline();
    if (failures == 0) {
        std::cout << "All C++ tests passed\n";
    } else {
        std::cerr << failures << " C++ test(s) failed\n";
    }
    return failures != 0;
}
