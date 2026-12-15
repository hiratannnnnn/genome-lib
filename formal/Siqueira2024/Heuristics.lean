import Siqueira2024.Packing
import GenomeLib.Search

set_option linter.style.header false

/-!
# Siqueira et al. (2024), Sections 3–4: Random Packings and the Genetic Algorithm

The gain function `g` is arbitrary (as in the paper, Sects. 3–4).  Randomness is
abstracted away: every statement holds for every outcome of the random choices
(starting vertex, BFS order, interleaving of parent cycles, mutation coin flips,
tournament winners).

* `bfsPack_spec` — BFS_PACK, started from any partial packing, terminates and
  returns a cycle packing extending it.
* `randomPackings_spec` — Algorithm 1 returns a cycle packing whose gain is
  maximum among the `r` generated packings.
* `crossover_spec`, `mutation_spec` — the offspring are cycle packings.
* `geneticAlgorithm_spec` — Algorithm 2 returns a cycle packing whose gain is at
  least that of every individual ever generated, in particular of the initial
  Random-Packings population; the best gain never decreases between generations.
-/

namespace Siqueira2024

open GenomeLib GenomeLib.Search

variable {S P : SString}

local notation "Sys" => packingSystem S P

/-- **BFS_PACK.** Any maximal run of BFS steps from a partial packing ends in a
complete cycle packing extending it; and no run is infinite. -/
theorem bfsPack_spec {H₀ H : Assignment S P} (h₀ : H₀.IsPartial) (hrun : (Sys).Run H₀ H)
    (hmax : ∀ H', ¬ (Sys).Step H H') : H.IsComplete ∧ Assignment.Le H₀ H :=
  (Sys).run_spec h₀ hrun hmax

theorem bfsPack_terminates : WellFounded (flip (Sys).Step) := (Sys).wellFounded

theorem bfsPack_exists {H₀ : Assignment S P} (h₀ : H₀.IsPartial) :
    ∃ H, (Sys).Run H₀ H ∧ H.IsComplete :=
  (Sys).exists_completion h₀

/-- A packing produced by BFS_PACK from the empty packing (one sample of RP). -/
def IsRPSample (H : Assignment S P) : Prop :=
  (Sys).Run (Assignment.empty S P) H ∧ ∀ H', ¬ (Sys).Step H H'

theorem rpSample_complete {H : Assignment S P} (h : IsRPSample H) : H.IsComplete :=
  (bfsPack_spec Assignment.empty_partial h.1 h.2).1

/-- **Algorithm 1 (Random Packings).** For `r ≥ 1` samples, the output is a
cycle packing with maximum gain among the samples. -/
theorem randomPackings_spec (g : Assignment S P → ℤ) (samples : List (Assignment S P))
    (hne : samples ≠ []) (hs : ∀ H ∈ samples, IsRPSample H) :
    ∃ H, bestOf g samples = some H ∧ H.IsComplete ∧ ∀ H' ∈ samples, g H' ≤ g H := by
  obtain ⟨H, hH⟩ := bestOf_isSome g hne
  obtain ⟨hmem, hmax⟩ := bestOf_spec g hH
  exact ⟨H, hH, rpSample_complete (hs H hmem), hmax⟩

/-- **Crossover.** Offering cycles (decisions) of the parents in any order,
keeping those that preserve partiality, and completing with BFS_PACK yields a
cycle packing. -/
theorem crossover_spec (pieces : List (Decision S P)) {child : Assignment S P}
    (hrun : (Sys).Run ((Sys).greedyAdd Assignment.add (Assignment.empty S P) pieces) child)
    (hmax : ∀ H', ¬ (Sys).Step child H') : child.IsComplete :=
  (Sys).crossover_spec Assignment.add Assignment.empty_partial pieces hrun hmax

/-- **Mutation.** Removing any cycles (decisions) of a packing and completing
with BFS_PACK yields a cycle packing. -/
theorem mutation_spec (H : Assignment S P) (hH : H.IsComplete) keepM keepS keepP
    {child : Assignment S P} (hrun : (Sys).Run (H.restrict keepM keepS keepP) child)
    (hmax : ∀ H', ¬ (Sys).Step child H') : child.IsComplete :=
  (bfsPack_spec (H.restrict_partial hH.1 keepM keepS keepP) hrun hmax).1

/-- **Algorithm 2 (Genetic Algorithm).**  For any run with elitism whose initial
population comes from Random Packings and whose offspring are cycle packings
(guaranteed by `crossover_spec` and `mutation_spec`), the output is a cycle
packing at least as good as every individual generated, in particular as good
as the best initial Random-Packings sample. -/
theorem geneticAlgorithm_spec (g : Assignment S P → ℤ) (R : GARun g)
    (h0 : ∀ H ∈ R.pop 0, IsRPSample H)
    (hoff : ∀ i, ∀ H ∈ R.offspring i, H.IsComplete) {k : ℕ} {H : Assignment S P}
    (hH : bestOf g (R.generated k) = some H) :
    H.IsComplete ∧ (∀ i ≤ k, ∀ H' ∈ R.pop i, g H' ≤ g H) :=
  R.result_spec Assignment.IsComplete (fun H h => rpSample_complete (h0 H h)) hoff hH

/-- The best gain never decreases from generation `i` to generation `j ≥ i`. -/
theorem geneticAlgorithm_monotone (g : Assignment S P → ℤ) (R : GARun g) {i j : ℕ}
    (hij : i ≤ j) {H : Assignment S P} (hH : H ∈ R.pop i) :
    ∃ H' ∈ R.pop j, g H ≤ g H' :=
  R.monotone hij hH

end Siqueira2024
