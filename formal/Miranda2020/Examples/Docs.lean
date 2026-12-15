import Miranda2020.Core.Signed
import Mathlib.Data.Fin.VecNotation

set_option linter.style.header false

/-!
# Worked examples from `docs/miranda/*.md`, checked by `decide`

The notes use one-based positions and values; here both are zero-based, so a
note's `π = (1 4 3 2 5)` becomes `![0, 3, 2, 1, 4]`, and `ρ(2,4)` becomes
`reversal 1 3`.
-/

namespace Miranda2020
namespace Examples

open GenomeLib Core

/-- Build a permutation from its table and the table of its inverse. -/
def mkPerm {n : ℕ} (f g : Fin n → Fin n) (h₁ : ∀ i, g (f i) = i := by decide)
    (h₂ : ∀ i, f (g i) = i := by decide) : Equiv.Perm (Fin n) :=
  ⟨f, g, h₁, h₂⟩

/-! ## `2020_definition.md` -/

/-- `π = (1 4 3 2 5)`. -/
def defRevEx : Equiv.Perm (Fin 5) := mkPerm ![0, 3, 2, 1, 4] ![0, 3, 2, 1, 4]

/-- `ρ(2,4)` sorts `π = (1 4 3 2 5)`. -/
example : ∀ p : Fin 5, (defRevEx * reversal 1 3 : Equiv.Perm (Fin 5)) p = p := by decide

/-- `π = (1 4 5 2 3 6)`. -/
def defTrEx : Equiv.Perm (Fin 6) := mkPerm ![0, 3, 4, 1, 2, 5] ![0, 3, 4, 1, 2, 5]

/-- `τ(2,4,6)` sorts `π = (1 4 5 2 3 6)`. -/
example : ∀ p : Fin 6,
    (defTrEx * transposition 1 3 5 (by decide) (by decide) (by decide) :
      Equiv.Perm (Fin 6)) p = p := by
  decide

/-- Fig. 1: absolute values of `π = (+3 −4 +6 −1 +5 −2)`. -/
def fig1 : Equiv.Perm (Fin 6) := mkPerm ![2, 3, 5, 0, 4, 1] ![3, 5, 0, 1, 4, 2]

/-- Fig. 1 has `8` inversions (the 8 edges of `G(π)`) and `γ(π) = 6`: every
element lies on some inversion. -/
example : Sec3.Inv fig1 = 8 ∧ ∀ p, ∃ q, Sec3.IsInversion fig1 p q ∨ Sec3.IsInversion fig1 q p := by
  decide

/-- `π = (+5 −4 +3 −1 +2)`. -/
def entSigned : Sec5.SignedPerm 5 :=
  ⟨mkPerm ![4, 3, 2, 0, 1] ![3, 4, 2, 1, 0], ![true, false, true, false, true]⟩

/-- Entropy example: `ent = 4+2+0+3+3 = 12`, `E⁻_even = {−4}` (position 2) and
`E⁺_odd = {+2}` (position 5). -/
example :
    (List.ofFn fun p => entSigned.elemEnt p) = [4, 2, 0, 3, 3] ∧ Sec4.Ent entSigned.abs = 12 ∧
      (∀ p, (entSigned.pos p = false ∧ Even (entSigned.elemEnt p)) ↔ p = 1) ∧
      (∀ p, (entSigned.pos p = true ∧ Odd (entSigned.elemEnt p)) ↔ p = 4) ∧
      E entSigned = 2 := by
  decide

/-! ## `2020_sec3_inversions.md` -/

/-- `π = (3 4 1 2)` has `Inv(π) = 4`. -/
example : Sec3.Inv (mkPerm (n := 4) ![2, 3, 0, 1] ![2, 3, 0, 1]) = 4 := by decide

/-! ## `2020_sec4_entropy.md` -/

/-- `π = (4 5 2 3 1)`. -/
def entEx : Equiv.Perm (Fin 5) := mkPerm ![3, 4, 1, 2, 0] ![4, 2, 3, 0, 1]

/-- Element entropies `3, 3, 1, 1, 4`, total `12`. -/
example : (List.ofFn fun p => Sec4.elemEnt entEx p) = [3, 3, 1, 1, 4] ∧ Sec4.Ent entEx = 12 := by
  decide

/-! ## `2020_sec7_short.md`, `2020_sec8_alpha.md`: arithmetic claims -/

/-- Lemma 15: for short transpositions the maximum of `(j−i)(k−j)/|τ|` is `2/3`,
attained at block sizes `(1, 2)` and `(2, 1)`. -/
example : ∀ a b : Fin 3, 1 ≤ a.val → 1 ≤ b.val → a.val + b.val ≤ 3 →
    3 * (a.val * b.val) ≤ 2 * (a.val + b.val) := by decide

/-- Lemma 23 arithmetic `2^{α−1}·k(k−1) + k ≤ k^α` (`α ≥ 3`) is tight at
`α = k = 3` and genuinely needs `k ≥ 3`: it fails for `k = 2`. -/
example : 2 ^ 2 * (3 * 2) + 3 = 3 ^ 3 ∧ ¬ (2 ^ 2 * (2 * 1) + 2 ≤ 2 ^ 3) := by decide

end Examples
end Miranda2020
