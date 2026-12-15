import Miranda2020.Core.Signed

set_option linter.style.header false

/-!
# Miranda 2020, Section 5: the score-function algorithm for signed permutations

Lemmas 2, 10, 11, 12 and Theorem 3 (cost `|β|`, models SbR̄ and SbR̄T).
The potential is `Φ(π) = 2·Inv(π) + |E⁻_even(π)| + |E⁺_odd(π)|`, so that
`φ(π, S) = (Φ(π) − Φ(π·S)) / f(S)`.
-/

namespace Miranda2020
namespace Sec5

open GenomeLib Core

variable {n : Nat}

/-- **Lemma 2** (Galvão et al. 2015). -/
theorem lemma2 (π : SignedPerm n) (i j : Fin n) (hadj : i.val + 1 = j.val) :
    E (sAct π (srev i j)) = E π :=
  Core.lemma2 π i j hadj

theorem sq_eq (L : ℕ) (h : 1 ≤ L) : L * (L - 1) + L = L * L := by
  obtain ⟨L', rfl⟩ : ∃ L', L = L' + 1 := ⟨L - 1, by omega⟩
  simp only [Nat.add_sub_cancel]; ring

/-- One allowed operation of length `L` decreases `Φ` by at most `L²`. -/
theorem phi_step (m : SModel) {lam : ℕ} {o : SOp n} (h : m.allowed lam o) (π : SignedPerm n) :
    Phi π ≤ Phi (sAct π o) + o.len * o.len := by
  have hb := s_allowed_bounds h
  have h1 := Core.inv_le_inv_mul_add π.abs o.perm
  have h2 := E_le π o
  have h3 := sq_eq o.len hb.1
  simp only [Phi, sAct_abs]
  omega

/-- **Lemma 10.** `φ(π, ρ̄) ≤ λ` for signed `λ`-reversals. -/
theorem lemma10 {lam : ℕ} {o : SOp n} (h : IsSRev lam o) (π : SignedPerm n) :
    Phi π ≤ Phi (sAct π o) + lam * o.len := by
  have := phi_step .rbar h π
  have := Nat.mul_le_mul_right o.len (s_allowed_bounds (m := .rbar) h).2.1
  omega

/-- **Lemma 11.** `φ(π, τ) ≤ λ` for `λ`-transpositions. -/
theorem lemma11 {lam : ℕ} {o : SOp n} (h : IsSTr lam o) (π : SignedPerm n) :
    Phi π ≤ Phi (sAct π o) + lam * o.len := by
  have hb : SModel.allowed .rbart lam o := Or.inr h
  have := phi_step .rbart hb π
  have := Nat.mul_le_mul_right o.len (s_allowed_bounds hb).2.1
  omega

/-- Lower bound: `c_λ(π) ≥ Φ(π)/λ` for SbR̄ and SbR̄T. -/
theorem lower_bound (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : SignedPerm n) :
    Phi π ≤ lam * sDist m lam 1 π := by
  have := (sSys n 1).le_distance (m.allowed lam) SSorted Phi 1 lam
    (zero_of_sSorted (fun σ h1 h2 => by simp [Phi, h1, h2])) (by
      intro σ o ho
      have := phi_step m ho σ
      have := Nat.mul_le_mul_right o.len (s_allowed_bounds ho).2.1
      simp only [sSys_act, sSys_cost, pow_one]
      omega) π (s_sortCosts_nonempty m hlam 1 π)
  simpa using this

/-- **Lemma 12.** If `π ≠ ι`, some super-short signed reversal has `φ ≥ 1`
(in fact `Φ` drops by exactly its length). -/
theorem lemma12 (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : SignedPerm n)
    (hπ : π ≠ SignedPerm.identity n) :
    ∃ o : SOp n, m.allowed lam o ∧ 1 ≤ o.len ∧ o.len ≤ 2 ∧ Phi (sAct π o) + o.len = Phi π :=
  s_witness m hlam π hπ

/-- **Theorem 3.** Algorithm 3 is a `λ`-approximation for SbR̄ and SbR̄T:
every greedy run `S` satisfies `f(S) ≤ Φ(π) ≤ λ·c_λ(π)`. -/
theorem theorem3 (m : SModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : SignedPerm n)
    (L : List (SOp n)) (hL : IsSGreedyRun m lam 1 π L) :
    (sSys n 1).total L ≤ lam * sDist m lam 1 π := by
  have h1 := s_greedy_cost_le m hlam 1 1 1 (by intro L _ _; simp) π L hL
  have h2 := lower_bound m hlam π
  omega

end Sec5
end Miranda2020
