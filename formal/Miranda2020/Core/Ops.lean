import Miranda2020.Core.Kendall
import Mathlib.Algebra.BigOperators.Intervals
import Mathlib.Order.Interval.Finset.Nat
import Mathlib.Tactic.Ring
import Mathlib.Tactic.Linarith

set_option linter.style.header false

/-!
# Concrete rearrangement operations

Positions are zero-based (`Fin n`); the paper's `ρ(i,j)` with `1 ≤ i < j ≤ n`
is `reversal (i-1) (j-1)` here, and `τ(i,j,k)` with `1 ≤ i < j < k ≤ n+1` is
`transposition (i-1) (j-1) (k-1)`.  Lengths are unchanged by this shift.

For each operation we bound the two quantities that the Kendall/footrule
triangle inequalities need (with `L` the length of the operation):

| operation        | `Inv β`              | `ent β`            |
|------------------|----------------------|--------------------|
| reversal         | `2·Inv ≤ L(L−1)`     | `2·ent ≤ L²`       |
| transposition    | `Inv ≤ (j−i)(k−j)`   | `ent ≤ 2(j−i)(k−j)`|
-/

namespace Miranda2020
namespace Core

open Finset

variable {n : Nat}

/-! ## Counting helpers -/

/-- Positions in the half-open interval `[a, b)`. -/
def window (n a b : ℕ) : Finset (Fin n) :=
  univ.filter fun p => a ≤ p.val ∧ p.val < b

theorem mem_window {a b : ℕ} {p : Fin n} : p ∈ window n a b ↔ a ≤ p.val ∧ p.val < b := by
  simp [window]

theorem card_window_le (a b : ℕ) : (window n a b).card ≤ b - a := by
  have h : (window n a b).card ≤ (Finset.Ico a b).card := by
    refine card_le_card_of_injOn Fin.val ?_ (Fin.val_injective.injOn)
    intro p hp
    rw [mem_coe, mem_window] at hp
    simp [hp.1, hp.2]
  simpa using h

/-- At most `c(c−1)/2` ordered pairs `x < y` inside a set of size `c`. -/
theorem two_mul_card_lt_pairs_le (s : Finset (Fin n)) :
    2 * ((s ×ˢ s).filter fun p => p.1 < p.2).card ≤ s.card * s.card - s.card := by
  set A := (s ×ˢ s).filter fun p => p.1 < p.2
  set B := (s ×ˢ s).filter fun p => p.2 < p.1
  have hAB : A.card = B.card := by
    refine card_bij (fun p _ => (p.2, p.1)) ?_ ?_ ?_
    · intro p hp
      simp only [A, B, mem_filter, mem_product] at hp ⊢
      exact ⟨⟨hp.1.2, hp.1.1⟩, hp.2⟩
    · intro p _ q _ h
      simp only [Prod.mk.injEq] at h
      exact Prod.ext h.2 h.1
    · intro q hq
      refine ⟨(q.2, q.1), ?_, rfl⟩
      simp only [A, B, mem_filter, mem_product] at hq ⊢
      exact ⟨⟨hq.1.2, hq.1.1⟩, hq.2⟩
  have hdisj : Disjoint A B := by
    rw [disjoint_left]
    intro p hA hB
    simp only [A, B, mem_filter] at hA hB
    exact lt_asymm hA.2 hB.2
  have hsub : A ∪ B ⊆ s.offDiag := by
    intro p hp
    rw [mem_offDiag]
    rcases mem_union.mp hp with h | h
    · simp only [A, mem_filter, mem_product] at h
      exact ⟨h.1.1, h.1.2, ne_of_lt h.2⟩
    · simp only [B, mem_filter, mem_product] at h
      exact ⟨h.1.1, h.1.2, ne_of_gt h.2⟩
  have := card_le_card hsub
  rw [card_union_of_disjoint hdisj, offDiag_card] at this
  omega

theorem mul_sub_self_mono {a b : ℕ} (h : a ≤ b) : a * a - a ≤ b * b - b := by
  have : a * a - a = a * (a - 1) := by rw [Nat.mul_sub_one]
  have : b * b - b = b * (b - 1) := by rw [Nat.mul_sub_one]
  have : a * (a - 1) ≤ b * (b - 1) := Nat.mul_le_mul h (by omega)
  omega

/-! ## Reversals -/

/-- The position map of the reversal of the closed interval `[i, j]`. -/
def revFun (i j : Fin n) (p : Fin n) : Fin n :=
  if h : i.val ≤ p.val ∧ p.val ≤ j.val then
    ⟨i.val + j.val - p.val, by have := j.isLt; omega⟩
  else p

theorem revFun_val (i j p : Fin n) :
    (revFun i j p).val =
      if i.val ≤ p.val ∧ p.val ≤ j.val then i.val + j.val - p.val else p.val := by
  unfold revFun
  split_ifs <;> rfl

theorem revFun_involutive (i j : Fin n) : Function.Involutive (revFun i j) := by
  intro p
  apply Fin.ext
  rw [revFun_val, revFun_val]
  split_ifs <;> omega

/-- The reversal `ρ(i, j)` as a permutation of positions: `(π · ρ) p = π (ρ p)`. -/
def reversal (i j : Fin n) : Equiv.Perm (Fin n) :=
  Function.Involutive.toPerm _ (revFun_involutive i j)

theorem reversal_val (i j p : Fin n) :
    (reversal i j p).val =
      if i.val ≤ p.val ∧ p.val ≤ j.val then i.val + j.val - p.val else p.val :=
  revFun_val i j p

theorem reversal_inv (i j : Fin n) : (reversal i j)⁻¹ = reversal i j := by
  refine Equiv.ext fun p => ?_
  rw [Equiv.Perm.inv_eq_iff_eq]
  apply Fin.ext
  rw [reversal_val, reversal_val]
  split_ifs <;> omega

theorem reversal_self (i : Fin n) : reversal i i = 1 := by
  ext p
  simp only [reversal_val, Equiv.Perm.coe_one, id_eq]
  split_ifs <;> omega

/-- Lemma 3 (reversal part, counting form): `2·Inv ρ ≤ L(L−1)`. -/
theorem two_mul_inv_reversal_le (i j : Fin n) (hij : i ≤ j) :
    2 * Sec3.Inv (reversal i j) ≤ (j.val - i.val + 1) * (j.val - i.val + 1 - 1) := by
  set s := window n i.val (j.val + 1)
  have hT := inv_le_card_of_subset (reversal i j)
    ((s ×ˢ s).filter fun p => p.1 < p.2) (by
      intro x y hxy hyx
      rw [Fin.lt_def] at hxy hyx
      rw [reversal_val, reversal_val] at hyx
      simp only [mem_filter, mem_product, s, mem_window, Fin.lt_def]
      split_ifs at hyx <;> omega)
  have hc := card_window_le (n := n) i.val (j.val + 1)
  have h2 := two_mul_card_lt_pairs_le s
  have h3 := mul_sub_self_mono (a := s.card) (b := j.val + 1 - i.val) hc
  have h4 : (j.val + 1 - i.val) * (j.val + 1 - i.val) - (j.val + 1 - i.val) =
      (j.val - i.val + 1) * (j.val - i.val + 1 - 1) := by
    rw [Nat.mul_sub_one]
    have : j.val + 1 - i.val = j.val - i.val + 1 := by
      have := Fin.le_def.mp hij; omega
    rw [this]
  omega

/-- `Σ_{t=0}^{m} |m − 2t|`, the entropy of a reversal of length `m+1`. -/
theorem two_mul_sum_dist_le (m : ℕ) :
    2 * ∑ t ∈ range (m + 1), Nat.dist m (2 * t) ≤ (m + 1) * (m + 1) := by
  induction m using Nat.strong_induction_on with
  | _ m ih =>
      match m with
      | 0 => simp [Nat.dist]
      | 1 => simp [Finset.sum_range_succ, Nat.dist]
      | m + 2 =>
          have hrec : ∑ t ∈ range (m + 2 + 1), Nat.dist (m + 2) (2 * t) =
              ∑ t ∈ range (m + 1), Nat.dist m (2 * t) + 2 * (m + 2) := by
            rw [Finset.sum_range_succ', Finset.sum_range_succ]
            have hshift : ∀ t ∈ range (m + 1),
                Nat.dist (m + 2) (2 * (t + 1)) = Nat.dist m (2 * t) := by
              intro t _; unfold Nat.dist; omega
            rw [Finset.sum_congr rfl hshift]
            have e1 : Nat.dist (m + 2) (2 * (m + 1 + 1)) = m + 2 := by
              unfold Nat.dist; omega
            have e2 : Nat.dist (m + 2) (2 * 0) = m + 2 := by
              unfold Nat.dist; omega
            rw [e1, e2]; ring
          have := ih m (by omega)
          rw [hrec]
          nlinarith

/-- Lemma 6 (reversal part, counting form): `2·ent ρ ≤ L²`. -/
theorem two_mul_ent_reversal_le (i j : Fin n) (hij : i ≤ j) :
    2 * Sec4.Ent (reversal i j) ≤ (j.val - i.val + 1) * (j.val - i.val + 1) := by
  have hij' := Fin.le_def.mp hij
  set g : ℕ → ℕ := fun m =>
    if i.val ≤ m ∧ m ≤ j.val then Nat.dist (i.val + j.val - m) m else 0 with hg
  have h1 : Sec4.Ent (reversal i j) = ∑ p : Fin n, g p.val := by
    unfold Sec4.Ent Sec4.elemEnt
    refine sum_congr rfl fun p _ => ?_
    rw [reversal_val]
    simp only [hg]
    split_ifs <;> simp [Nat.dist]
  have h2 : ∑ p : Fin n, g p.val = ∑ m ∈ range n, g m :=
    Fin.sum_univ_eq_sum_range g n
  have h3 : ∑ m ∈ range n, g m = ∑ m ∈ Finset.Ico i.val (j.val + 1),
      Nat.dist (i.val + j.val - m) m := by
    rw [← Finset.sum_filter_add_sum_filter_not (range n) (fun m => i.val ≤ m ∧ m ≤ j.val)]
    have hz : ∑ m ∈ (range n).filter (fun m => ¬(i.val ≤ m ∧ m ≤ j.val)), g m = 0 := by
      apply sum_eq_zero
      intro m hm
      rw [mem_filter] at hm
      simp [hg, hm.2]
    rw [hz, add_zero]
    have hs : (range n).filter (fun m => i.val ≤ m ∧ m ≤ j.val) = Finset.Ico i.val (j.val + 1) := by
      ext m
      simp only [mem_filter, mem_range, Finset.mem_Ico]
      have := j.isLt
      omega
    rw [hs]
    refine sum_congr rfl fun m hm => ?_
    rw [Finset.mem_Ico] at hm
    simp [hg, show i.val ≤ m ∧ m ≤ j.val by omega]
  have h4 : ∑ m ∈ Finset.Ico i.val (j.val + 1), Nat.dist (i.val + j.val - m) m =
      ∑ t ∈ range (j.val - i.val + 1), Nat.dist (j.val - i.val) (2 * t) := by
    rw [Finset.sum_Ico_eq_sum_range]
    have : j.val + 1 - i.val = j.val - i.val + 1 := by omega
    rw [this]
    refine sum_congr rfl fun t ht => ?_
    rw [mem_range] at ht
    unfold Nat.dist
    omega
  rw [h1, h2, h3, h4]
  exact two_mul_sum_dist_le (j.val - i.val)

/-! ## Transpositions -/

/-- The position map of the transposition `τ(i, j, k)`: the blocks `[i, j)` and
`[j, k)` are exchanged. -/
def trFun (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) (p : Fin n) : Fin n :=
  if h : i ≤ p.val ∧ p.val < i + (k - j) then ⟨p.val + (j - i), by omega⟩
  else if h' : i + (k - j) ≤ p.val ∧ p.val < k then ⟨p.val - (k - j), by omega⟩
  else p

theorem trFun_val (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) (p : Fin n) :
    (trFun i j k hij hjk hk p).val =
      if i ≤ p.val ∧ p.val < i + (k - j) then p.val + (j - i)
      else if i + (k - j) ≤ p.val ∧ p.val < k then p.val - (k - j)
      else p.val := by
  unfold trFun
  split_ifs <;> rfl

theorem trFun_injective (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) :
    Function.Injective (trFun (n := n) i j k hij hjk hk) := by
  intro p q h
  have h' := congrArg Fin.val h
  rw [trFun_val, trFun_val] at h'
  apply Fin.ext
  split_ifs at h' <;> omega

/-- The transposition `τ(i, j, k)` as a permutation of positions. -/
noncomputable def transposition (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) :
    Equiv.Perm (Fin n) :=
  Equiv.ofBijective _ (Finite.injective_iff_bijective.mp (trFun_injective i j k hij hjk hk))

theorem transposition_val (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) (p : Fin n) :
    (transposition i j k hij hjk hk p).val =
      if i ≤ p.val ∧ p.val < i + (k - j) then p.val + (j - i)
      else if i + (k - j) ≤ p.val ∧ p.val < k then p.val - (k - j)
      else p.val :=
  trFun_val i j k hij hjk hk p

/-- Lemma 3 (transposition part, counting form): `Inv τ ≤ (j−i)(k−j)`. -/
theorem inv_transposition_le (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) :
    Sec3.Inv (transposition i j k hij hjk hk) ≤ (k - j) * (j - i) := by
  have h := inv_le_card_of_subset (transposition i j k hij hjk hk)
    (window n i (i + (k - j)) ×ˢ window n (i + (k - j)) k) (by
      intro x y hxy hyx
      rw [Fin.lt_def] at hxy hyx
      rw [transposition_val, transposition_val] at hyx
      simp only [mem_product, mem_window]
      split_ifs at hyx <;> omega)
  rw [card_product] at h
  have h1 := card_window_le (n := n) i (i + (k - j))
  have h2 := card_window_le (n := n) (i + (k - j)) k
  have h3 : (window n i (i + (k - j))).card * (window n (i + (k - j)) k).card ≤
      (i + (k - j) - i) * (k - (i + (k - j))) := Nat.mul_le_mul h1 h2
  have e1 : i + (k - j) - i = k - j := by omega
  have e2 : k - (i + (k - j)) = j - i := by omega
  rw [e1, e2] at h3
  omega

/-- Lemma 6 (transposition part): `ent τ ≤ 2(j−i)(k−j)`. -/
theorem ent_transposition_le (i j k : ℕ) (hij : i < j) (hjk : j < k) (hk : k ≤ n) :
    Sec4.Ent (transposition i j k hij hjk hk) ≤ 2 * ((k - j) * (j - i)) := by
  set A := window n i (i + (k - j))
  set B := window n (i + (k - j)) k
  have hpt : ∀ p : Fin n, Nat.dist (transposition i j k hij hjk hk p).val p.val ≤
      (if p ∈ A then j - i else 0) + (if p ∈ B then k - j else 0) := by
    intro p
    rw [transposition_val]
    simp only [A, B, mem_window]
    unfold Nat.dist
    split_ifs <;> omega
  have h := ent_le_sum_of_le _ _ hpt
  rw [sum_add_distrib, ← sum_filter, ← sum_filter, sum_const, sum_const,
    nsmul_eq_mul, nsmul_eq_mul, Nat.cast_id, Nat.cast_id] at h
  have hA : (univ.filter fun p => p ∈ A) = A := by ext; simp
  have hB : (univ.filter fun p => p ∈ B) = B := by ext; simp
  rw [hA, hB] at h
  have h1 := card_window_le (n := n) i (i + (k - j))
  have h2 := card_window_le (n := n) (i + (k - j)) k
  have e1 : i + (k - j) - i = k - j := by omega
  have e2 : k - (i + (k - j)) = j - i := by omega
  rw [e1] at h1
  rw [e2] at h2
  have := Nat.mul_le_mul_right (j - i) h1
  have := Nat.mul_le_mul_right (k - j) h2
  nlinarith

/-! ## Adjacent swaps -/

/-- Swapping an adjacent inversion with `ρ(i, i+1)` removes exactly one
inversion.  This is the step used in Lemmas 5, 12, 20, 22. -/
theorem inv_reversal_adjacent (π : Equiv.Perm (Fin n)) (i j : Fin n)
    (hadj : i.val + 1 = j.val) (hinv : π j < π i) :
    Sec3.Inv (π * reversal i j) + 1 = Sec3.Inv π := by
  rw [inv_mul_eq, reversal_inv, inv_eq_card_disagree]
  have hset : disagree 1 π = insert (i, j) (disagree (reversal i j) π) := by
    ext p
    rw [mem_insert, mem_disagree, mem_disagree]
    simp only [Equiv.Perm.coe_one, id_eq, Fin.lt_def, reversal_val, Prod.ext_iff,
      Fin.ext_iff]
    by_cases h1 : p.1.val = i.val ∧ p.2.val = j.val
    · have e1 : p.1 = i := Fin.ext h1.1
      have e2 : p.2 = j := Fin.ext h1.2
      rw [e1, e2]
      simp only [Fin.lt_def] at hinv
      constructor
      · intro _; left; exact ⟨rfl, rfl⟩
      · intro _; exact ⟨by omega, hinv⟩
    · by_cases h2 : p.1.val = j.val ∧ p.2.val = i.val
      · have e1 : p.1 = j := Fin.ext h2.1
        have e2 : p.2 = i := Fin.ext h2.2
        rw [e1, e2]
        simp only [Fin.lt_def] at hinv
        constructor
        · intro h; omega
        · rintro (h | h)
          · omega
          · omega
      · constructor
        · rintro ⟨h3, h4⟩
          right
          refine ⟨?_, h4⟩
          split_ifs <;> omega
        · rintro (h | ⟨h3, h4⟩)
          · exact absurd h h1
          · refine ⟨?_, h4⟩
            split_ifs at h3 <;> omega
  have hnot : (i, j) ∉ disagree (reversal i j) π := by
    rw [mem_disagree]
    simp only [Fin.lt_def, reversal_val]
    split_ifs <;> omega
  rw [hset, card_insert_of_notMem hnot]

/-- The adjacent transposition `τ(i, i+1, i+2)` equals the reversal `ρ(i, i+1)`. -/
theorem transposition_adjacent_eq (i : ℕ) (hk : i + 2 ≤ n) :
    transposition (n := n) i (i + 1) (i + 2) (by omega) (by omega) hk =
      reversal ⟨i, by omega⟩ ⟨i + 1, by omega⟩ := by
  ext p
  rw [transposition_val, reversal_val]
  dsimp only
  split_ifs <;> omega

end Core
end Miranda2020
