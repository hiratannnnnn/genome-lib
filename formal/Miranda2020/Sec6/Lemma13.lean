import Miranda2020.Core.Signed
import Miranda2020.Sec6.Transfer

set_option linter.style.header false

/-!
# Miranda 2020, Section 6: Lemma 13 for the concrete distances

`c^M_λ(π) ≥ c^M_{λ'}(π)` whenever `λ ≤ λ'`; in particular `c^M_λ(π) ≥ c^M_n(π)`.
This discharges the hypothesis `UnrestrictedLeBounded` used by the algebraic
transfer theorem `Sec6.transfer_approx` (Theorems 4–6).  Lemma 14
(simulating a long operation by `λ`-operations, Miranda et al. 2019) is still
an assumption there.
-/

namespace Miranda2020
namespace Sec6

open GenomeLib Core Sec5

variable {n : Nat}

theorem uAllowed_mono (m : UModel) {lam lam' : ℕ} (hle : lam ≤ lam') (o : UOp n)
    (h : m.allowed lam o) : m.allowed lam' o := by
  have hr : IsRev lam o → IsRev lam' o := by
    rintro ⟨i, j, a, b, c, d⟩; exact ⟨i, j, a, b, c, le_trans d hle⟩
  have ht : IsTr lam o → IsTr lam' o := by
    rintro ⟨i, j, k, a, b, c, d, e, f⟩; exact ⟨i, j, k, a, b, c, d, e, le_trans f hle⟩
  cases m with
  | r => exact hr h
  | t => exact ht h
  | rt => exact h.imp hr ht

theorem sAllowed_mono (m : SModel) {lam lam' : ℕ} (hle : lam ≤ lam') (o : SOp n)
    (h : m.allowed lam o) : m.allowed lam' o := by
  have hr : IsSRev lam o → IsSRev lam' o := by
    rintro ⟨i, j, a, b, c⟩; exact ⟨i, j, a, b, le_trans c hle⟩
  have ht : IsSTr lam o → IsSTr lam' o := by
    rintro ⟨i, j, k, a, b, c, d, e⟩; exact ⟨i, j, k, a, b, c, d, le_trans e hle⟩
  cases m with
  | rbar => exact hr h
  | rbart => exact h.imp hr ht

/-- **Lemma 13 (unsigned).** -/
theorem lemma13_unsigned (m : UModel) {lam lam' : ℕ} (hlam : 2 ≤ lam) (hle : lam ≤ lam')
    (α : ℕ) (π : Equiv.Perm (Fin n)) :
    uDist m lam' α π ≤ uDist m lam α π :=
  (uSys n α).distance_anti _ _ _ π (uAllowed_mono m hle) (sortCosts_nonempty m hlam α π)

/-- **Lemma 13 (signed).** -/
theorem lemma13_signed (m : SModel) {lam lam' : ℕ} (hlam : 2 ≤ lam) (hle : lam ≤ lam')
    (α : ℕ) (π : SignedPerm n) :
    sDist m lam' α π ≤ sDist m lam α π :=
  (sSys n α).distance_anti _ _ _ π (sAllowed_mono m hle) (s_sortCosts_nonempty m hlam α π)

/-- Lemma 13 in the form used by `transfer_approx`. -/
theorem lemma13_transfer (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (hn : lam ≤ n)
    (π : Equiv.Perm (Fin n)) :
    UnrestrictedLeBounded (uDist m n 1 π : ℝ) (uDist m lam 1 π : ℝ) := by
  unfold UnrestrictedLeBounded
  exact_mod_cast lemma13_unsigned m hlam hn 1 π

end Sec6
end Miranda2020
