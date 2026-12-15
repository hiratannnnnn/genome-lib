import Miranda2020.Core.Signed
import Miranda2020.Sec5.Approx
import Miranda2020.Sec8.Unsigned

set_option linter.style.header false

/-!
# Miranda 2020, Section 8: signed permutations with cost `|β|^α`

* Corollary 1 (`α ≥ 2`): `φ ≤ 1`, i.e. `c_λ(π) ≥ Φ(π)`.
* Lemma 22 / Theorem 10 (`α ≥ 2`): Algorithm 3 is a `2^α`-approximation.
* Theorem 11 (`α ≥ 2`): a `3`-approximation, via the two lower bounds
  `c ≥ 2^{α−1}·Inv(π)` and `c ≥ |E⁻_even| + |E⁺_odd|`.
* Theorem 12 (`α ≥ 3`, SbR̄): `c^{r̄}_λ(π) = 2^α·Inv(π) + |E⁻_even| + |E⁺_odd|`,
  attained by super-short reversals.
-/

namespace Miranda2020
namespace Sec8

open GenomeLib Core Sec5

variable {n : Nat}

/-- **Corollary 1.** For `α ≥ 2`, `c_λ(π) ≥ Φ(π)`. -/
theorem corollary1 (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (β : ℕ) (π : SignedPerm n) :
    Phi π ≤ sDist m lam (β + 2) π := by
  have := (sSys n (β + 2)).le_distance (m.allowed lam) SSorted Phi 1 1
    (zero_of_sSorted (fun σ h1 h2 => by simp [Phi, h1, h2])) (by
      intro σ o ho
      have h1 := Sec5.phi_step m ho σ
      have hL := (s_allowed_bounds ho).1
      have h2 : o.len * o.len ≤ o.len ^ (β + 2) := by
        calc o.len * o.len = o.len ^ 2 := by ring
          _ ≤ o.len ^ (β + 2) := Nat.pow_le_pow_right hL (by omega)
      simp only [sSys_act, sSys_cost]
      omega) π (s_sortCosts_nonempty m hlam _ π)
  simpa using this

/-- **Theorem 10.** For `α ≥ 2`, Algorithm 3 is a `2^α`-approximation. -/
theorem theorem10 (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (β : ℕ) (π : SignedPerm n)
    (L : List (SOp n)) (hL : IsSGreedyRun m lam (β + 2) π L) :
    (sSys n (β + 2)).total L ≤ 2 ^ (β + 2) * sDist m lam (β + 2) π := by
  have h1 := s_greedy_cost_le m hlam (β + 2) 1 (2 ^ (β + 2)) (by
    intro L h1 h2
    interval_cases L
    · rw [one_pow, one_mul, mul_one]; exact Nat.one_le_two_pow
    · rw [one_mul, Nat.mul_comm]; omega) π L hL
  have h2 := corollary1 m hlam β π
  have := Nat.mul_le_mul_left (2 ^ (β + 2)) h2
  omega

/-- Lower bound `c_λ(π) ≥ 2^{α−1}·Inv(π)` for signed models, `α ≥ 2`. -/
theorem signed_inv_lower (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (β : ℕ) (π : SignedPerm n) :
    2 ^ (β + 1) * Sec3.Inv π.abs ≤ sDist m lam (β + 2) π := by
  have := (sSys n (β + 2)).le_distance (m.allowed lam) SSorted (fun σ => Sec3.Inv σ.abs)
    (2 ^ (β + 1)) 1 (zero_of_sSorted (fun σ h1 _ => h1)) (by
      intro σ o ho
      have h1 := Core.inv_le_inv_mul_add σ.abs o.perm
      have h2 := pow_bound_two β o.len _ (s_allowed_bounds ho).2.2.1
      have h3 := Nat.mul_le_mul_left (2 ^ (β + 1)) h1
      rw [Nat.mul_add] at h3
      simp only [sSys_act, sSys_cost, sAct_abs, one_mul]
      omega) π (s_sortCosts_nonempty m hlam _ π)
  simpa using this

/-- Lower bound `c_λ(π) ≥ |E⁻_even(π)| + |E⁺_odd(π)|` for any `α ≥ 1`. -/
theorem signed_E_lower (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (β : ℕ) (π : SignedPerm n) :
    E π ≤ sDist m lam (β + 1) π := by
  have := (sSys n (β + 1)).le_distance (m.allowed lam) SSorted E 1 1
    (zero_of_sSorted (fun σ _ h2 => h2)) (by
      intro σ o ho
      have h1 := E_le σ o
      have hb := s_allowed_bounds ho
      have h2 : o.len ≤ o.len ^ (β + 1) := by
        calc o.len = o.len ^ 1 := (pow_one _).symm
          _ ≤ o.len ^ (β + 1) := Nat.pow_le_pow_right hb.1 (by omega)
      simp only [sSys_act, sSys_cost]
      omega) π (s_sortCosts_nonempty m hlam _ π)
  simpa using this

/-- **Theorem 11.** For `α ≥ 2`, sorting by super-short signed reversals (first
removing inversions with length-2 reversals, then fixing signs) costs at most
`3·c_λ(π)` for SbR̄ and SbR̄T. -/
theorem theorem11 (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (β : ℕ) (π : SignedPerm n) :
    ∃ L : List (SOp n), (∀ o ∈ L, m.allowed lam o) ∧ SSorted ((sSys n (β + 2)).run π L) ∧
      (sSys n (β + 2)).total L ≤ 3 * sDist m lam (β + 2) π := by
  obtain ⟨L, hL, hs, hc⟩ := s_exists_sort_le m hlam (β + 2) π
  refine ⟨L, hL, hs, ?_⟩
  have h1 := signed_inv_lower m hlam β π
  have h2 : E π ≤ sDist m lam (β + 2) π := signed_E_lower m hlam (β + 1) π
  have e : 2 ^ (β + 2) * Sec3.Inv π.abs = 2 * (2 ^ (β + 1) * Sec3.Inv π.abs) := by ring
  rw [e] at hc
  omega

/-- `2^{α}·I + L ≤ L^α` for `α ≥ 3`, `L ≥ 3`, `2I ≤ L(L−1)` (Lemma 23 arithmetic). -/
theorem pow_bound_three_add (γ L I : ℕ) (hL : 3 ≤ L) (hI : 2 * I ≤ L * (L - 1)) :
    2 ^ (γ + 3) * I + L ≤ L ^ (γ + 3) := by
  have hp : 2 ^ γ ≤ L ^ γ := Nat.pow_le_pow_left (by omega) γ
  have h1 : 1 ≤ 2 ^ γ := Nat.one_le_two_pow
  have hq : 4 * (L * (L - 1)) + L ≤ L * L * L := by
    obtain ⟨L', rfl⟩ : ∃ L', L = L' + 3 := ⟨L - 3, by omega⟩
    have : L' + 3 - 1 = L' + 2 := by omega
    rw [this]; nlinarith
  calc 2 ^ (γ + 3) * I + L = 2 ^ γ * (4 * (2 * I)) + L := by ring
    _ ≤ 2 ^ γ * (4 * (L * (L - 1))) + 2 ^ γ * L := by
        have := Nat.mul_le_mul_left (2 ^ γ) (Nat.mul_le_mul_left 4 hI)
        have := Nat.le_mul_of_pos_left L h1
        omega
    _ = 2 ^ γ * (4 * (L * (L - 1)) + L) := by ring
    _ ≤ L ^ γ * (L * L * L) := Nat.mul_le_mul hp hq
    _ = L ^ (γ + 3) := by ring

/-- For `α ≥ 3`, every signed reversal `ρ̄` satisfies
`2^α·ΔInv + ΔE ≤ |ρ̄|^α` (this is the content of Lemma 23). -/
theorem lemma23_step {lam : ℕ} (γ : ℕ) {o : SOp n} (h : IsSRev lam o) (π : SignedPerm n) :
    2 ^ (γ + 3) * Sec3.Inv π.abs + E π ≤
      2 ^ (γ + 3) * Sec3.Inv (sAct π o).abs + E (sAct π o) + o.len ^ (γ + 3) := by
  obtain ⟨i, j, hij, rfl, hlam⟩ := h
  have hb := s_allowed_bounds (m := .rbar) ⟨i, j, hij, rfl, hlam⟩
  have hI := Core.inv_le_inv_mul_add π.abs (srev i j).perm
  have hE := E_le π (srev i j)
  have hlen : (srev i j).len = j.val - i.val + 1 := rfl
  have hij' := Fin.le_def.mp hij
  simp only [sAct_abs]
  rcases Nat.lt_or_ge (j.val - i.val + 1) 3 with hsmall | hbig
  · rcases Nat.lt_or_ge (j.val - i.val + 1) 2 with h1 | h2
    · -- length 1: no inversion change
      have hL1 : (srev i j).len = 1 := by omega
      have : Sec3.Inv (srev i j).perm = 0 := by
        have := hb.2.2.1; rw [hL1] at this; omega
      rw [hL1, one_pow]
      have := hb.2.2.2; rw [hL1] at this
      have hI0 : Sec3.Inv π.abs ≤ Sec3.Inv (π.abs * (srev i j).perm) := by omega
      have := Nat.mul_le_mul_left (2 ^ (γ + 3)) hI0
      omega
    · -- length 2: Lemma 2, `E` unchanged
      have hL2 : (srev i j).len = 2 := by omega
      have hInv : Sec3.Inv (srev i j).perm ≤ 1 := by
        have := hb.2.2.1; rw [hL2] at this; omega
      have hE2 := Core.lemma2 π i j (by omega)
      rw [hL2, hE2]
      have : 2 ^ (γ + 3) * Sec3.Inv π.abs ≤
          2 ^ (γ + 3) * Sec3.Inv (π.abs * (srev i j).perm) + 2 ^ (γ + 3) * 1 :=
        by rw [← Nat.mul_add]; exact Nat.mul_le_mul_left _ (by omega)
      omega
  · have := pow_bound_three_add γ (srev i j).len _ (by omega) hb.2.2.1
    have := Nat.mul_le_mul_left (2 ^ (γ + 3)) hI
    have := hb.2.2.2
    nlinarith

/-- **Theorem 12.** For `α ≥ 3`, SbR̄ is solved exactly:
`c^{r̄}_λ(π) = 2^α·Inv(π) + |E⁻_even(π)| + |E⁺_odd(π)|`. -/
theorem theorem12 {lam : ℕ} (hlam : 2 ≤ lam) (γ : ℕ) (π : SignedPerm n) :
    sDist .rbar lam (γ + 3) π = 2 ^ (γ + 3) * Sec3.Inv π.abs + E π := by
  have hlow := (sSys n (γ + 3)).le_distance (SModel.allowed .rbar lam) SSorted
    (fun σ => 2 ^ (γ + 3) * Sec3.Inv σ.abs + E σ) 1 1
    (zero_of_sSorted (fun σ h1 h2 => by simp [h1, h2])) (by
      intro σ o ho
      have := lemma23_step γ ho σ
      simp only [sSys_act, sSys_cost]
      omega) π (s_sortCosts_nonempty .rbar hlam _ π)
  obtain ⟨L, hL, hs, hc⟩ := s_exists_sort_le .rbar hlam (γ + 3) π
  have hup := (sSys n (γ + 3)).distance_le _ _ π L hL hs
  unfold sDist
  simp only [one_mul] at hlow
  omega

end Sec8
end Miranda2020
