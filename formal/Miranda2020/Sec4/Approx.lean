import Miranda2020.Core.Unsigned
import Mathlib.GroupTheory.Perm.Basic

set_option linter.style.header false

/-!
# Miranda 2020, Section 4: the entropy-based algorithm

Lemmas 6–9 and Theorem 2 (cost `|β|`, models SbR, SbT, SbRT).

* Lemma 6: `Δent(π, β) / |β| ≤ λ/2`.
* Lemma 7: `c_λ(π) ≥ 2·ent(π)/λ`.
* Lemma 8: if `ent(π) > 0` there are `i < j` with `π_i ≥ j` and `π_j ≤ i`.
* Lemma 9: exchanging `π_i` and `π_j` lowers `ent` by `2(j−i)` using
  `2(j−i)−1` super-short operations, i.e. with efficiency `≥ 1/2`.
* Theorem 2: Algorithm 2 is a `λ`-approximation.
-/

namespace Miranda2020
namespace Sec4

open GenomeLib Core Finset

variable {n : Nat}

/-- **Lemma 6.** `Δent(π, β)/|β| ≤ λ/2`. -/
theorem lemma6 (m : UModel) {lam : ℕ} {o : UOp n} (h : m.allowed lam o) (π : Equiv.Perm (Fin n)) :
    2 * Ent π ≤ 2 * Ent (π * o.perm) + lam * o.len := by
  have hb := allowed_bounds h
  have h1 := Core.ent_le_ent_mul_add π o.perm
  have h2 : o.len * o.len ≤ lam * o.len := Nat.mul_le_mul_right _ hb.2.1
  omega

/-- **Lemma 7.** `c_λ(π) ≥ 2·ent(π)/λ` for SbR, SbT, SbRT. -/
theorem lemma7 (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n)) :
    2 * Ent π ≤ lam * uDist m lam 1 π := by
  refine le_uDist_ent m lam 1 2 lam ?_ π (sortCosts_nonempty m hlam 1 π)
  intro o ho
  have hb := allowed_bounds ho
  rw [pow_one]
  exact le_trans hb.2.2.2 (Nat.mul_le_mul_right _ hb.2.1)

/-! ## Lemma 8 -/

theorem exists_lt_apply (π : Equiv.Perm (Fin n)) (h : π ≠ Sec3.ι n) :
    ∃ p : Fin n, p.val < (π p).val := by
  by_contra hall
  push Not at hall
  apply h
  have hsum : ∑ p : Fin n, (π p).val = ∑ p : Fin n, p.val :=
    Equiv.sum_comp π (fun q => q.val)
  have heq := (Finset.sum_eq_sum_iff_of_le (fun p _ => hall p)).mp hsum
  ext p
  simpa [Sec3.ι] using heq p (mem_univ p)

/-- **Lemma 8.** If `π ≠ ι` there are positions `i < j` with `π_i ≥ j` and
`π_j ≤ i`. -/
theorem lemma8 (π : Equiv.Perm (Fin n)) (h : π ≠ Sec3.ι n) :
    ∃ i j : Fin n, i < j ∧ j.val ≤ (π i).val ∧ (π j).val ≤ i.val := by
  classical
  set A := univ.filter fun p : Fin n => p < π p
  have hA : A.Nonempty := by
    obtain ⟨p, hp⟩ := exists_lt_apply π h
    exact ⟨p, by simpa [A] using Fin.lt_def.mpr hp⟩
  set i := A.max' hA
  have hi : i.val < (π i).val := by
    have hmem := A.max'_mem hA
    rw [mem_filter] at hmem
    exact Fin.lt_def.mp hmem.2
  have hmax : ∀ p : Fin n, i < p → (π p).val ≤ p.val := by
    intro p hp
    by_contra hc
    push Not at hc
    have : p ∈ A := by simpa [A] using Fin.lt_def.mpr hc
    exact absurd (A.le_max' p this) (not_le.mpr hp)
  set v := π i
  by_contra hno
  push Not at hno
  -- every `j ∈ (i, v]` has `i < π j ≤ j ≤ v`
  set W := window n (i.val + 1) (v.val + 1)
  have hmaps : ∀ j ∈ W, π j ∈ W := by
    intro j hj
    rw [mem_window] at hj ⊢
    have hij : i < j := Fin.lt_def.mpr (by omega)
    have h1 := hno i j hij (by omega)
    have h2 := hmax j hij
    omega
  have himg : W.image π = W := by
    apply eq_of_subset_of_card_le
    · intro q hq
      obtain ⟨j, hj, rfl⟩ := mem_image.mp hq
      exact hmaps j hj
    · rw [card_image_of_injective _ π.injective]
  have hv : v ∈ W := by rw [mem_window]; omega
  rw [← himg] at hv
  obtain ⟨j, hj, hjv⟩ := mem_image.mp hv
  have : j = i := π.injective hjv
  rw [this, mem_window] at hj
  omega

/-! ## Lemma 9: the fallback exchange -/

theorem reversal_adjacent_eq_swap (i j : Fin n) (hadj : i.val + 1 = j.val) :
    reversal i j = Equiv.swap i j := by
  ext p
  rw [reversal_val, Equiv.swap_apply_def]
  split_ifs <;> simp_all [Fin.ext_iff] <;> omega

theorem run_eq_mul_prod (α : ℕ) (π : Equiv.Perm (Fin n)) (L : List (UOp n)) :
    (uSys n α).run π L = π * (L.map UOp.perm).prod := by
  induction L generalizing π with
  | nil => simp
  | cons o L ih => rw [System.run_cons, ih]; simp [mul_assoc]

/-- The exchange `swap i j` is a product of `2(j−i)−1` adjacent swaps. -/
theorem exists_adj_decomp (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) :
    ∀ (d : ℕ) (i j : Fin n), j.val = i.val + d + 1 →
      ∃ L : List (UOp n), (∀ o ∈ L, m.allowed lam o ∧ o.len = 2) ∧
        L.length = 2 * d + 1 ∧ (L.map UOp.perm).prod = Equiv.swap i j := by
  intro d
  induction d with
  | zero =>
      intro i j hj
      refine ⟨[adjOp i j], ?_, rfl, ?_⟩
      · intro o ho
        simp only [List.mem_singleton] at ho
        subst ho
        exact ⟨adjOp_allowed m hlam i j (by omega), rfl⟩
      · simp [adjOp, reversal_adjacent_eq_swap i j (by omega)]
  | succ d ih =>
      intro i j hj
      set k : Fin n := ⟨i.val + 1, by have := j.isLt; omega⟩
      obtain ⟨L', hL', hlen, hprod⟩ := ih k j (by simp [k]; omega)
      have hik : i.val + 1 = k.val := rfl
      refine ⟨adjOp i k :: L' ++ [adjOp i k], ?_, ?_, ?_⟩
      · intro o ho
        simp only [List.cons_append, List.mem_cons, List.mem_append] at ho
        rcases ho with rfl | ho | rfl | ho
        · exact ⟨adjOp_allowed m hlam i k hik, rfl⟩
        · exact hL' o ho
        · exact ⟨adjOp_allowed m hlam i k hik, rfl⟩
        · simp at ho
      · simp [hlen]; ring
      · have hs : (adjOp i k).perm = Equiv.swap i k := reversal_adjacent_eq_swap i k hik
        simp only [List.cons_append, List.map_cons, List.map_append, List.map_nil,
          List.prod_cons, List.prod_append, List.prod_nil, mul_one, hs, hprod]
        have hki : k ≠ i := by intro h; rw [Fin.ext_iff] at h; simp [k] at h
        have hji : j ≠ i := by intro h; rw [Fin.ext_iff] at h; omega
        have hjk : j ≠ k := by intro h; rw [Fin.ext_iff] at h; simp [k] at h; omega
        have := Equiv.swap_apply_apply (Equiv.swap i k) k j
        rw [Equiv.swap_apply_right, Equiv.swap_apply_of_ne_of_ne hji hjk, Equiv.swap_inv] at this
        rw [this, ← mul_assoc]

/-- Exchanging `π_i ≥ j` and `π_j ≤ i` lowers the entropy by exactly `2(j−i)`. -/
theorem ent_swap (π : Equiv.Perm (Fin n)) (i j : Fin n) (hij : i < j)
    (hi : j.val ≤ (π i).val) (hj : (π j).val ≤ i.val) :
    Ent (π * Equiv.swap i j) + 2 * (j.val - i.val) = Ent π := by
  classical
  have hij' := Fin.lt_def.mp hij
  have hne : i ≠ j := ne_of_lt hij
  unfold Ent elemEnt
  have hj_mem : j ∈ univ.erase i := mem_erase.mpr ⟨hne.symm, mem_univ j⟩
  rw [← add_sum_erase _ _ (mem_univ i), ← add_sum_erase _ _ hj_mem,
    ← add_sum_erase _ _ (mem_univ i), ← add_sum_erase _ _ hj_mem]
  have hrest : ∑ x ∈ (univ.erase i).erase j, Nat.dist ((π * Equiv.swap i j) x).val x.val =
      ∑ x ∈ (univ.erase i).erase j, Nat.dist (π x).val x.val := by
    refine sum_congr rfl fun x hx => ?_
    have hxj : x ≠ j := (mem_erase.mp hx).1
    have hxi : x ≠ i := (mem_erase.mp (mem_erase.mp hx).2).1
    rw [Equiv.Perm.mul_apply, Equiv.swap_apply_of_ne_of_ne hxi hxj]
  rw [hrest]
  simp only [Equiv.Perm.mul_apply, Equiv.swap_apply_left, Equiv.swap_apply_right]
  unfold Nat.dist
  omega

/-- **Lemma 9.** If `ent(π) > 0`, a sequence of super-short operations lowers
the entropy with efficiency at least `1/2`: `f(S) ≤ 2·Δent(π, S)`. -/
theorem lemma9 (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n))
    (h : Ent π ≠ 0) :
    ∃ L : List (UOp n), (∀ o ∈ L, m.allowed lam o) ∧
      Ent ((uSys n 1).run π L) < Ent π ∧
      (uSys n 1).total L + 2 * Ent ((uSys n 1).run π L) ≤ 2 * Ent π := by
  have hπ : π ≠ Sec3.ι n := fun he => h ((ent_eq_zero_iff_eq_identity π).mpr he)
  obtain ⟨i, j, hij, hi, hj⟩ := lemma8 π hπ
  have hij' := Fin.lt_def.mp hij
  obtain ⟨L, hL, hlen, hprod⟩ := exists_adj_decomp m hlam (j.val - i.val - 1) i j (by omega)
  have hrun : (uSys n 1).run π L = π * Equiv.swap i j := by rw [run_eq_mul_prod, hprod]
  have htot : (uSys n 1).total L = 2 * L.length := by
    have : ∀ L' : List (UOp n), (∀ o ∈ L', o.len = 2) → (uSys n 1).total L' = 2 * L'.length := by
      intro L' hL'
      induction L' with
      | nil => simp
      | cons o L' ih =>
          rw [System.total_cons, ih (fun o' ho' => hL' o' (List.mem_cons_of_mem o ho')),
            uSys_cost, hL' o List.mem_cons_self]
          simp; ring
    exact this L (fun o ho => (hL o ho).2)
  have hent := ent_swap π i j hij hi hj
  refine ⟨L, fun o ho => (hL o ho).1, ?_, ?_⟩
  · rw [hrun]; omega
  · rw [hrun, htot, hlen]; omega

/-- Existence form of the upper bound: every permutation is sorted with
`f(S) ≤ 2·ent(π)`. -/
theorem exists_sort_ent (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n)) :
    ∃ L : List (UOp n), (∀ o ∈ L, m.allowed lam o) ∧ Sorted ((uSys n 1).run π L) ∧
      (uSys n 1).total L ≤ 2 * Ent π := by
  obtain ⟨L, hL, hz, hc⟩ := (uSys n 1).upper_bound (m.allowed lam) Ent 1 2 (by
    intro σ hσ
    obtain ⟨L, hL, hlt, hc⟩ := lemma9 m hlam σ hσ
    exact ⟨L, hL, hlt, by simpa using hc⟩) π
  exact ⟨L, hL, (ent_eq_zero_iff_eq_identity _).mp hz, by simpa using hc⟩

/-! ## Theorem 2 -/

/-- A run of Algorithm 2, viewed as a list of *blocks*: each block is either one
greedy operation or one Lemma 9 fallback sequence, and every block has
efficiency `≥ 1/2`, i.e. `f(B) ≤ 2·Δent`. -/
def IsAlg2Run (m : UModel) (lam : ℕ) (π : Equiv.Perm (Fin n)) (B : List (List (UOp n))) : Prop :=
  (∀ b ∈ B, ∀ o ∈ b, m.allowed lam o) ∧
    ∀ pre b post, B = pre ++ b :: post →
      (uSys n 1).total b + 2 * Ent ((uSys n 1).run π (pre.flatten ++ b)) ≤
        2 * Ent ((uSys n 1).run π pre.flatten)

/-- The block-level system: a block acts by running its operations. -/
def blockSys (n : ℕ) : System (Equiv.Perm (Fin n)) (List (UOp n)) where
  act σ b := (uSys n 1).run σ b
  cost b := (uSys n 1).total b

theorem blockSys_run (π : Equiv.Perm (Fin n)) (B : List (List (UOp n))) :
    (blockSys n).run π B = (uSys n 1).run π B.flatten := by
  induction B generalizing π with
  | nil => rfl
  | cons b B ih =>
      rw [System.run_cons, ih, List.flatten_cons, System.run_append]; rfl

theorem blockSys_total (B : List (List (UOp n))) :
    (blockSys n).total B = (uSys n 1).total B.flatten := by
  induction B with
  | nil => rfl
  | cons b B ih => rw [System.total_cons, ih, List.flatten_cons, System.total_append]; rfl

/-- **Algorithm 2 cost bound.** `f(S) ≤ 2·ent(π)`. -/
theorem alg2_cost_le (m : UModel) (lam : ℕ) (π : Equiv.Perm (Fin n))
    (B : List (List (UOp n))) (hB : IsAlg2Run m lam π B) :
    (uSys n 1).total B.flatten ≤ 2 * Ent π := by
  have := (blockSys n).cost_le_of_steps Ent 1 2 B π (by
    intro pre b post hsplit
    have := hB.2 pre b post hsplit
    rw [one_mul]
    show (uSys n 1).total b + 2 * Ent ((uSys n 1).run ((blockSys n).run π pre) b) ≤
      2 * Ent ((blockSys n).run π pre)
    rw [blockSys_run, ← System.run_append]
    exact this)
  rw [blockSys_total] at this
  omega

/-- **Theorem 2.** Algorithm 2 is a `λ`-approximation for SbR, SbT, SbRT. -/
theorem theorem2 (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n))
    (B : List (List (UOp n))) (hB : IsAlg2Run m lam π B) :
    (uSys n 1).total B.flatten ≤ lam * uDist m lam 1 π :=
  le_trans (alg2_cost_le m lam π B hB) (lemma7 m hlam π)

/-- **Theorem 2 (existence form).** A sorting sequence of cost at most
`λ·c_λ(π)` always exists (and the fallback alone achieves it). -/
theorem theorem2_exists (m : UModel) {lam : ℕ} (hlam : 2 ≤ lam) (π : Equiv.Perm (Fin n)) :
    ∃ L : List (UOp n), (∀ o ∈ L, m.allowed lam o) ∧ Sorted ((uSys n 1).run π L) ∧
      (uSys n 1).total L ≤ lam * uDist m lam 1 π := by
  obtain ⟨L, hL, hs, hc⟩ := exists_sort_ent m hlam π
  exact ⟨L, hL, hs, le_trans hc (lemma7 m hlam π)⟩

end Sec4
end Miranda2020
