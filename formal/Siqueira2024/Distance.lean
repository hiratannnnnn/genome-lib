import GenomeLib.SignedString
import Mathlib.Algebra.BigOperators.Group.List.Basic
import Mathlib.Tactic.Linarith
import Mathlib.Tactic.Ring
import Mathlib.Tactic.Positivity

set_option linter.style.header false

/-!
# Siqueira et al. (2024), Section 5: gain, Lemma 1, Algorithm 3, Theorem 1

A cycle packing is abstracted by `|Σ_SP|` and the list of run counts of its
cycles.  This is all that the gain `g(H) = |H| − Σ λ(C)`, the lower bound
`lb = |Σ_SP| − 1 − |H| + Σ λ(C)` and Lemma 1 depend on.

* `indelPot` : `λ(C) = ⌈(Λ(C)+1)/2⌉` if `Λ(C) > 0`, else `0`.
* `RemRun`   : the effect of `REM_RUN` described in the proof of Lemma 1: the
  cycle `C` with `r` runs is split into `|Q| + 1` cycles, one carrying the
  remaining runs (`0` if `r = 1`, `1` if `r = 2`, `r − 2` if `r ≥ 4`), and
  `|Σ_SP|` grows by `|Q|`.
* `lemma1`   : `REM_RUN` decreases `|Σ_SP| − |H| + Σ λ(C)` by exactly one.
* `algorithm3_correct` : the output sequence transforms `S` into `P`.
* `theorem1` : with an exact reversal solver, Algorithm 3 is a
  1.5-approximation for RID (given the two cited results as hypotheses).
-/

namespace Siqueira2024

open GenomeLib GenomeLib.SString

/-- Indel potential `λ(C)` of a cycle with `r` runs. -/
def indelPot (r : ℕ) : ℕ := if r = 0 then 0 else (r + 2) / 2

/-- `indelPot r = ⌈(r+1)/2⌉` for `r > 0`. -/
theorem indelPot_ceil {r : ℕ} (hr : 0 < r) :
    r + 1 ≤ 2 * indelPot r ∧ 2 * indelPot r ≤ r + 2 := by
  unfold indelPot; rw [if_neg (by omega)]; omega

/-- An abstract cycle packing: `|Σ_SP|` and the run count of each cycle. -/
structure PState where
  common : ℕ
  runs : List ℕ

namespace PState

/-- `Σ_{C ∈ H} λ(C)`. -/
def potential (s : PState) : ℕ := (s.runs.map indelPot).sum

/-- The gain `g(H) = |H| − Σ λ(C)` used by RP and GA. -/
def gain (s : PState) : ℤ := s.runs.length - s.potential

/-- `lb(S, P) = |Σ_SP| − 1 − |H| + Σ λ(C)` (Willing et al. 2021). -/
def lb (s : PState) : ℤ := s.common - 1 - s.runs.length + s.potential

theorem lb_eq_sub_gain (s : PState) : s.lb = s.common - 1 - s.gain := by
  unfold lb gain; ring

end PState

/-- Runs remaining in the modified cycle after removing one run. -/
def remainder (r : ℕ) : ℕ := if r = 1 then 0 else if r = 2 then 1 else r - 2

/-- The core arithmetic of Lemma 1: `λ` drops by exactly one.  This holds for
every `r ≥ 1`; the parity fact "Λ(C) is 1 or even" (Alexandrino et al. 2022) is
not needed for the count. -/
theorem indelPot_remainder {r : ℕ} (hr : 0 < r) : indelPot (remainder r) + 1 = indelPot r := by
  unfold indelPot remainder
  by_cases h1 : r = 1
  · subst h1; decide
  · by_cases h2 : r = 2
    · subst h2; decide
    · rw [if_neg h1, if_neg h2, if_neg (by omega : r - 2 ≠ 0), if_neg (by omega : r ≠ 0)]
      omega

/-- One application of `REM_RUN`, as described in the proof of Lemma 1. -/
inductive RemRun : PState → PState → Prop
  | mk (c q r : ℕ) (pre rest : List ℕ) (hr : 0 < r) :
      RemRun ⟨c, pre ++ r :: rest⟩ ⟨c + q, pre ++ remainder r :: List.replicate q 0 ++ rest⟩

theorem sum_replicate_zero (q : ℕ) : ((List.replicate q 0).map indelPot).sum = 0 := by
  induction q with
  | zero => rfl
  | succ q ih => simp [List.replicate_succ, indelPot]

/-- **Lemma 1.** `REM_RUN` decreases `|Σ_SP| − |H| + Σ λ(C)` (equivalently `lb`)
by one; `|Σ_SP| − |H|` is unchanged, `Σ λ(C)` drops by one, and the gain
increases by `|Q| + 1`. -/
theorem lemma1 {s t : PState} (h : RemRun s t) :
    t.lb + 1 = s.lb ∧ t.potential + 1 = s.potential ∧
      (t.common : ℤ) - t.runs.length = (s.common : ℤ) - s.runs.length := by
  cases h with
  | mk c q r pre rest hr =>
      have key := indelPot_remainder hr
      have hz := sum_replicate_zero q
      simp only [PState.lb, PState.potential, List.map_append, List.map_cons, List.sum_append,
        List.sum_cons, List.length_append, List.length_cons, List.length_replicate, hz] at *
      refine ⟨?_, by omega, ?_⟩ <;> push_cast <;> omega

/-- `k` successive applications of `REM_RUN`. -/
inductive RemRunChain : ℕ → PState → PState → Prop
  | refl (s : PState) : RemRunChain 0 s s
  | step {k : ℕ} {s t u : PState} : RemRun s t → RemRunChain k t u → RemRunChain (k + 1) s u

theorem chain_spec {k : ℕ} {s u : PState} (h : RemRunChain k s u) :
    u.lb + k = s.lb ∧ u.potential + k = s.potential ∧
      (u.common : ℤ) - u.runs.length = (s.common : ℤ) - s.runs.length := by
  induction h with
  | refl => simp
  | step hst _ ih =>
      obtain ⟨h1, h2, h3⟩ := lemma1 hst
      refine ⟨by push_cast; linarith [ih.1], by omega, by linarith [ih.2.2]⟩

/-- The loop of Algorithm 3 performs exactly `Σ λ(C)` insertions: it stops when
no run is left, i.e. when the potential is `0`. -/
theorem number_of_indels {k : ℕ} {s u : PState} (h : RemRunChain k s u) (hu : u.potential = 0) :
    k = s.potential := by
  have := (chain_spec h).2.1; omega

/-- **Algorithm 3 is correct.**  Let `L'` take `S` to `S'`, let the insertions
`L''` take `P` to `P'`, and let `L'''` (from `R_ALG`) take `S'` to `P'`.  Then
`L' ++ L''' ++ reverse(L'' with insertions replaced by deletions)` takes `S` to
`P`, and has `|L'| + |L''| + |L'''|` operations. -/
theorem algorithm3_correct {S P S' P' : SString} {L₁ L₂ L₃ : List Op}
    (h₁ : applyAll S L₁ = S') (h₂ : applyAll P L₂ = P') (hins : ∀ o ∈ L₂, o.IsIns)
    (hvalid : ValidRun P L₂) (h₃ : applyAll S' L₃ = P') :
    applyAll S (L₁ ++ L₃ ++ L₂.reverse.map Op.insToDel) = P ∧
      (L₁ ++ L₃ ++ L₂.reverse.map Op.insToDel).length = L₁.length + L₂.length + L₃.length := by
  refine ⟨?_, by simp; omega⟩
  rw [applyAll_append, applyAll_append, h₁, h₃, ← h₂]
  exact undo_insertions L₂ P hins hvalid

/-- **Theorem 1.**  Suppose
* (Willing et al. 2021) `lb(S, P) ≤ d_RID(S, P)`;
* (Brito et al. 2021, Thm. 7) once no run is left, the exact reversal distance
  satisfies `d_R ≤ 1.5·(|Σ_SP| − 1 − |H|)`.
If Algorithm 3 performs `k` `REM_RUN` steps (insertions) until no run is left and
then `d_R` reversals, its output has length at most `1.5·d_RID(S, P)`. -/
theorem theorem1 {k : ℕ} {s₀ s_f : PState} (hchain : RemRunChain k s₀ s_f)
    (hnoruns : s_f.potential = 0) (dR dRID : ℕ)
    (hBrito : 2 * (dR : ℤ) ≤ 3 * ((s_f.common : ℤ) - 1 - s_f.runs.length))
    (hWilling : s₀.lb ≤ dRID) :
    2 * ((k : ℤ) + dR) ≤ 3 * dRID := by
  obtain ⟨h1, _, _⟩ := chain_spec hchain
  have hf : s_f.lb = (s_f.common : ℤ) - 1 - s_f.runs.length := by
    simp [PState.lb, hnoruns]
  have hk : (0 : ℤ) ≤ k := by positivity
  linarith

end Siqueira2024
