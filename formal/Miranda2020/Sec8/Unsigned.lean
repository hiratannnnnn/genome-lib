import Miranda2020.Core.Unsigned

set_option linter.style.header false

/-!
# Miranda 2020, Section 8: unsigned permutations with cost `|β|^α`

Formalised for natural exponents `α` (the paper allows real `α`; the regimes
`α ≥ 2` and `α ≥ 3` are covered by `α = β + 2` and `α = γ + 3`).

* Lemma 18/19 for `α ≥ 2`: `c_λ(π) ≥ 2^{α−1}·Inv(π)`.
* Lemma 18/19 for `α ≥ 3`: `c_λ(π) ≥ 2^α·Inv(π)`.
* Lemma 20: Algorithm 1 costs at most `2^α·Inv(π)`.
* Theorem 8 (`α ≥ 2`): 2-approximation.
* Theorem 9 (`α ≥ 3`): Algorithm 1 is optimal.
-/

namespace Miranda2020
namespace Sec8

open GenomeLib Core

variable {n : Nat}

/-- `2^{α−1}·Inv β ≤ |β|^α` for `α ≥ 2`, from `2·Inv β ≤ L(L−1)`. -/
theorem pow_bound_two (β L I : ℕ) (hI : 2 * I ≤ L * (L - 1)) :
    2 ^ (β + 1) * I ≤ L ^ (β + 2) := by
  rcases Nat.lt_or_ge L 2 with hL | hL
  · interval_cases L <;> simp_all
  · have hp : 2 ^ β ≤ L ^ β := Nat.pow_le_pow_left hL β
    calc 2 ^ (β + 1) * I = 2 ^ β * (2 * I) := by ring
      _ ≤ 2 ^ β * (L * (L - 1)) := Nat.mul_le_mul_left _ hI
      _ ≤ L ^ β * (L * L) := Nat.mul_le_mul hp (Nat.mul_le_mul_left _ (Nat.sub_le _ _))
      _ = L ^ (β + 2) := by ring

/-- `2^α·Inv β ≤ |β|^α` for `α ≥ 3` (uses `4(L−1) ≤ L²`). -/
theorem pow_bound_three (γ L I : ℕ) (hI : 2 * I ≤ L * (L - 1)) :
    2 ^ (γ + 3) * I ≤ L ^ (γ + 3) := by
  rcases Nat.lt_or_ge L 2 with hL | hL
  · interval_cases L <;> simp_all
  · have hp : 2 ^ γ ≤ L ^ γ := Nat.pow_le_pow_left hL γ
    have hq : 4 * (L * (L - 1)) ≤ L * L * L := by
      obtain ⟨L', rfl⟩ : ∃ L', L = L' + 1 := ⟨L - 1, by omega⟩
      simp only [Nat.add_sub_cancel]
      nlinarith [sq_nonneg ((L' : ℤ) - 1)]
    calc 2 ^ (γ + 3) * I = 2 ^ γ * (4 * (2 * I)) := by ring
      _ ≤ 2 ^ γ * (4 * (L * (L - 1))) := Nat.mul_le_mul_left _ (Nat.mul_le_mul_left _ hI)
      _ ≤ L ^ γ * (L * L * L) := Nat.mul_le_mul hp hq
      _ = L ^ (γ + 3) := by ring

/-- **Lemma 19 (`α ≥ 2`).** `c_λ(π) ≥ 2^{α−1}·Inv(π)`. -/
theorem lemma19_two (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (β : ℕ) (π : Equiv.Perm (Fin n)) :
    2 ^ (β + 1) * Sec3.Inv π ≤ uDist m lam (β + 2) π := by
  have := le_uDist_inv m lam (β + 2) (2 ^ (β + 1)) 1 (by
    intro o ho
    rw [one_mul]
    exact pow_bound_two β o.len _ (allowed_bounds ho).2.2.1) π (sortCosts_nonempty m hlam _ π)
  simpa using this

/-- **Lemma 19 (`α ≥ 3`).** `c_λ(π) ≥ 2^α·Inv(π)`. -/
theorem lemma19_three (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (γ : ℕ) (π : Equiv.Perm (Fin n)) :
    2 ^ (γ + 3) * Sec3.Inv π ≤ uDist m lam (γ + 3) π := by
  have := le_uDist_inv m lam (γ + 3) (2 ^ (γ + 3)) 1 (by
    intro o ho
    rw [one_mul]
    exact pow_bound_three γ o.len _ (allowed_bounds ho).2.2.1) π (sortCosts_nonempty m hlam _ π)
  simpa using this

/-- **Lemma 20.** Algorithm 1 costs at most `2^α·Inv(π)`. -/
theorem lemma20 (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (α : ℕ) (π : Equiv.Perm (Fin n))
    (L : List (UOp n)) (hL : IsGreedyRun m lam α π L) :
    (uSys n α).total L ≤ 2 ^ α * Sec3.Inv π :=
  greedy_cost_le m hlam α π L hL

/-- **Theorem 8.** For `α ≥ 2`, Algorithm 1 is a 2-approximation for SbR, SbT, SbRT. -/
theorem theorem8 (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (β : ℕ) (π : Equiv.Perm (Fin n))
    (L : List (UOp n)) (hL : IsGreedyRun m lam (β + 2) π L) :
    (uSys n (β + 2)).total L ≤ 2 * uDist m lam (β + 2) π := by
  have h1 := lemma20 m hlam (β + 2) π L hL
  have h2 := lemma19_two m hlam β π
  have e : 2 ^ (β + 2) = 2 * 2 ^ (β + 1) := by ring
  rw [e] at h1
  nlinarith

/-- **Theorem 9.** For `α ≥ 3`, Algorithm 1 is optimal for SbR, SbT, SbRT:
every greedy run attains `c_λ(π) = 2^α·Inv(π)`. -/
theorem theorem9 (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (γ : ℕ) (π : Equiv.Perm (Fin n))
    (L : List (UOp n)) (hL : IsGreedyRun m lam (γ + 3) π L)
    (hsorted : Sorted ((uSys n (γ + 3)).run π L))
    (hallowed : ∀ o ∈ L, m.allowed lam o) :
    (uSys n (γ + 3)).total L = uDist m lam (γ + 3) π ∧
      uDist m lam (γ + 3) π = 2 ^ (γ + 3) * Sec3.Inv π := by
  have h1 := lemma20 m hlam (γ + 3) π L hL
  have h2 := lemma19_three m hlam γ π
  have h3 := (uSys n (γ + 3)).distance_le _ _ π L hallowed hsorted
  exact ⟨by unfold uDist at *; omega, by unfold uDist at *; omega⟩

end Sec8
end Miranda2020
