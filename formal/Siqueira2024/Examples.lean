import Siqueira2024.Packing
import Siqueira2024.Distance

set_option linter.style.header false

/-!
# Worked examples from Siqueira et al. (2024), checked by `decide`

Strings are written without the extension `+0 … +(M+1)`; positions are
zero-based (the paper's `S₁` is `S[0]`).
-/

namespace Siqueira2024
namespace Examples

open GenomeLib GenomeLib.SString

/-! ## Example 1 -/

def ex1 : SString := ofInts [1, 2, -1, 4, -3, 1, -4, 3]

example : alphabet ex1 = {1, 2, 3, 4} ∧ ex1.length = 8 ∧
    ex1[0]! = SGene.ofInt 1 ∧ ex1[6]! = SGene.ofInt (-4) ∧
    occ 1 ex1 = 3 ∧ occ 2 ex1 = 1 ∧ occ 3 ex1 = 2 ∧ occ 4 ex1 = 2 ∧
    IsSingleton 2 ex1 ∧ IsReplica 1 ex1 ∧ IsReplica 3 ex1 ∧ IsReplica 4 ex1 := by
  decide

/-! ## Figures 1–2: `S = (+1 −2 −2 −1 −2 +3)`, `P = (+2 +2 −1 +2 −4 +3)` -/

def fig1S : SString := ofInts [1, -2, -2, -1, -2, 3]
def fig1P : SString := ofInts [2, 2, -1, 2, -4, 3]

/-- Red edges required (`max(0, occ(α,S) − occ(α,P))`) and correspondences
(`min`): gene 1 needs one red edge in `S`, gene 4 one red edge in `P`, gene 2
has three correspondences. -/
example : occ 1 fig1S - occ 1 fig1P = 1 ∧ occ 4 fig1P - occ 4 fig1S = 1 ∧
    min (occ 2 fig1S) (occ 2 fig1P) = 3 ∧ occ 2 fig1S - occ 2 fig1P = 0 := by
  decide

/-- Positions of `S` and `P`. -/
def sI (k : ℕ) (h : k < fig1S.length := by decide) : Fin fig1S.length := ⟨k, h⟩
def pI (k : ℕ) (h : k < fig1P.length := by decide) : Fin fig1P.length := ⟨k, h⟩

/-- A cycle packing of `G(S, P)`: `+1 ↔ −1`, the three 2's in order, `+3 ↔ +3`;
the second 1 of `S` and the 4 of `P` are unmatched. -/
def fig2 : Assignment fig1S fig1P :=
  ⟨{(sI 0, pI 2), (sI 1, pI 0), (sI 2, pI 1), (sI 4, pI 3), (sI 5, pI 5)}, {sI 3}, {pI 4}⟩

example : fig2.IsComplete := by decide

/-- Using both 1's of `S` as unmatched exceeds the quota: not even partial. -/
example : ¬ (⟨{(sI 1, pI 0), (sI 2, pI 1), (sI 4, pI 3), (sI 5, pI 5)}, {sI 0, sI 3}, {pI 4}⟩ :
    Assignment fig1S fig1P).IsPartial := by decide

/-- Matching genes with different labels is not allowed. -/
example : ¬ (⟨{(sI 0, pI 0)}, ∅, ∅⟩ : Assignment fig1S fig1P).IsPartial := by decide

/-! ## Figure 5: `REM_RUN` on strings without replicas -/

def fig5S : SString := ofInts [-10, 2, 1, -4, 9, -7, 5]
def fig5P : SString := ofInts [2, 3, -8, 4, 5, -6]

/-- `REM_RUN` inserts `Q = (+1 +7 −9)` to the right of `+2` in `P`. -/
example : insertAt fig5P 1 (ofInts [1, 7, -9]) = ofInts [2, 1, 7, -9, 3, -8, 4, 5, -6] := by
  decide

/-- Lemma 1 says `|Σ_SP|` grows by `|Q| = 3`.  This holds for the common genes
`Σ_S ∩ Σ_P` (3 → 6) but not for `Σ_S ∪ Σ_P` (10 → 10), so `Σ_SP` must be read as
the intersection. -/
example : NoReplicas fig5S ∧ NoReplicas fig5P ∧
    (common fig5S fig5P).card = 3 ∧
    (common fig5S (insertAt fig5P 1 (ofInts [1, 7, -9]))).card = 6 ∧
    (alphabet fig5S ∪ alphabet fig5P).card = 10 ∧
    (alphabet fig5S ∪ alphabet (insertAt fig5P 1 (ofInts [1, 7, -9]))).card = 10 := by
  decide

/-! ## Indel potential -/

/-- `λ(C) = ⌈(Λ+1)/2⌉`: 0, 1, 2, 2, 3, 3 runs ↦ 0, 1, 2, 2, 3, 3. -/
example : (List.range 6).map indelPot = [0, 1, 2, 2, 3, 3] := by decide

end Examples
end Siqueira2024
