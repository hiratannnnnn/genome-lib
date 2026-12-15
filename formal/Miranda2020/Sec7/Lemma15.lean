import Miranda2020.Core.Unsigned

set_option linter.style.header false

/-!
# Miranda 2020, Section 7: Lemma 15 (SbT with `λ = 3`)

For short transpositions `ΔInv(π, τ) / |τ| ≤ 2/3`, hence `c^t_3(π) ≥ (3/2)·Inv(π)`,
and the inversion-based greedy algorithm is a `4/3`-approximation.
-/

namespace Miranda2020
namespace Sec7

open GenomeLib Core

variable {n : Nat}

/-- Short transpositions remove at most `2/3` inversions per unit cost. -/
theorem lemma15_step {o : UOp n} (h : IsTr 3 o) (π : Equiv.Perm (Fin n)) :
    3 * Sec3.Inv π ≤ 3 * Sec3.Inv (π * o.perm) + 2 * o.len := by
  have h1 := Core.inv_le_inv_mul_add π o.perm
  have h2 := tr_inv_bound_short h
  omega

/-- Lower bound `c^t_3(π) ≥ (3/2)·Inv(π)`. -/
theorem lemma15_lower (π : Equiv.Perm (Fin n)) :
    3 * Sec3.Inv π ≤ 2 * uDist .t 3 1 π := by
  refine le_uDist_inv .t 3 1 3 2 ?_ π (sortCosts_nonempty .t (by norm_num) 1 π)
  intro o ho
  rw [pow_one]
  exact tr_inv_bound_short ho

/-- **Lemma 15.** The greedy algorithm is a `4/3`-approximation for SbT with
`λ = 3`: `3·f(S) ≤ 4·c^t_3(π)`. -/
theorem lemma15 (π : Equiv.Perm (Fin n)) (L : List (UOp n)) (hL : IsGreedyRun .t 3 1 π L) :
    3 * (uSys n 1).total L ≤ 4 * uDist .t 3 1 π := by
  have h1 := greedy_cost_le .t (by norm_num) 1 π L hL
  have h2 := lemma15_lower π
  simp only [pow_one] at h1
  omega

end Sec7
end Miranda2020
