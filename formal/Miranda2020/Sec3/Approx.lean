import Miranda2020.Core.Unsigned

set_option linter.style.header false

/-!
# Miranda 2020, Section 3: the inversion-based greedy algorithm

Lemmas 3–5 and Theorem 1, for concrete reversals and transpositions with cost
`f(β) = |β|` (`α = 1`).  Zero-based positions; see `Core/Ops.lean`.
-/

namespace Miranda2020
namespace Sec3

open GenomeLib Core

variable {n : Nat}

/-- **Lemma 3 (reversals).** `ΔInv(π, ρ) / |ρ| ≤ (λ−1)/2`. -/
theorem lemma3_reversal {lam : ℕ} {o : UOp n} (h : IsRev lam o) (π : Equiv.Perm (Fin n)) :
    2 * Inv π ≤ 2 * Inv (π * o.perm) + (lam - 1) * o.len := by
  have hb := allowed_bounds (m := .r) h
  have h1 := inv_le_inv_mul_add π o.perm
  have h2 : o.len * (o.len - 1) ≤ (lam - 1) * o.len := by
    rw [Nat.mul_comm]; exact Nat.mul_le_mul_right _ (by omega)
  omega

/-- **Lemma 3 (transpositions).** `ΔInv(π, τ) / |τ| ≤ λ/4`. -/
theorem lemma3_transposition {lam : ℕ} {o : UOp n} (h : IsTr lam o) (π : Equiv.Perm (Fin n)) :
    4 * Inv π ≤ 4 * Inv (π * o.perm) + lam * o.len := by
  have hb := allowed_bounds (m := .t) h
  have h4 := tr_inv_bound h
  have h1 := inv_le_inv_mul_add π o.perm
  have h2 : o.len * o.len ≤ lam * o.len := Nat.mul_le_mul_right _ hb.2.1
  omega

/-- **Lemma 4 (SbR, SbRT).** `c_λ(π) ≥ 2·Inv(π)/(λ−1)`. -/
theorem lemma4_r_rt (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n)) :
    2 * Inv π ≤ (lam - 1) * uDist m lam 1 π := by
  refine le_uDist_inv m lam 1 2 (lam - 1) ?_ π (sortCosts_nonempty m hlam 1 π)
  intro o ho
  have hb := allowed_bounds ho
  rw [pow_one, Nat.mul_comm (lam - 1)]
  exact le_trans hb.2.2.1 (Nat.mul_le_mul_left _ (by omega))

/-- **Lemma 4 (SbT).** `c^t_λ(π) ≥ 4·Inv(π)/λ`. -/
theorem lemma4_t {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n)) :
    4 * Inv π ≤ lam * uDist .t lam 1 π := by
  refine le_uDist_inv .t lam 1 4 lam ?_ π (sortCosts_nonempty .t hlam 1 π)
  intro o ho
  have hb := allowed_bounds (m := .t) ho
  rw [pow_one]
  exact le_trans (tr_inv_bound ho) (Nat.mul_le_mul_right _ hb.2.1)

/-- **Lemma 4 (chain).** `c^r_λ(π) ≥ c^{rt}_λ(π)`. -/
theorem lemma4_rt_le_r {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ) (π : Equiv.Perm (Fin n)) :
    uDist .rt lam α π ≤ uDist .r lam α π :=
  (uSys n α).distance_anti _ _ _ π (fun _ h => Or.inl h) (sortCosts_nonempty .r hlam α π)

/-- **Lemma 5.** `c_λ(π) ≤ 2·Inv(π)` for all three models. -/
theorem lemma5 (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n)) :
    uDist m lam 1 π ≤ 2 * Inv π := by
  obtain ⟨L, hL, hs, hc⟩ := exists_sort_le m hlam 1 π
  exact le_trans ((uSys n 1).distance_le _ _ π L hL hs) (by simpa using hc)

/-- **Theorem 1 (SbR, SbRT).** Algorithm 1 is a `(λ−1)`-approximation:
every greedy run `S` satisfies `f(S) ≤ (λ−1)·c_λ(π)`. -/
theorem theorem1_r_rt (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n))
    (L : List (UOp n)) (hL : IsGreedyRun m lam 1 π L) :
    (uSys n 1).total L ≤ (lam - 1) * uDist m lam 1 π := by
  have h1 := greedy_cost_le m hlam 1 π L hL
  have h2 := lemma4_r_rt m hlam π
  simp only [pow_one] at h1
  omega

/-- **Theorem 1 (SbT).** Algorithm 1 is a `(λ/2)`-approximation:
`2·f(S) ≤ λ·c^t_λ(π)`. -/
theorem theorem1_t {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n))
    (L : List (UOp n)) (hL : IsGreedyRun .t lam 1 π L) :
    2 * (uSys n 1).total L ≤ lam * uDist .t lam 1 π := by
  have h1 := greedy_cost_le .t hlam 1 π L hL
  have h2 := lemma4_t hlam π
  simp only [pow_one] at h1
  omega

end Sec3
end Miranda2020
